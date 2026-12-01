#include "Detector.hpp"

#include <cmath>

#include "../tokenizer/tokenizer.hpp"

void PlagiarismDetector::addToClass(FreqMap& cls, const std::vector<std::string>& tokens) {
    cls.insert_tokens(tokens);
    for (const auto& t : tokens) vocabulary_.insert(t);
    tokensTrained_ += tokens.size();
}

void PlagiarismDetector::addSourceTokens(const std::vector<std::string>& tokens) {
    // Each document is added separately so no edge is created across the boundary
    // between the end of one file and the start of the next.
    markov_.addSource(tokens);
    addToClass(plagiarized_, tokens);
    ++sourceDocs_;
}

void PlagiarismDetector::addLabelledTokens(const std::vector<std::string>& tokens, Label label) {
    if (label == Label::Unknown) return;
    addToClass(label == Label::Plagiarized ? plagiarized_ : original_, tokens);
    ++labelledDocs_;
}

void PlagiarismDetector::addSources(const std::vector<Document>& sources) {
    for (const auto& doc : sources) addSourceTokens(tokenize(doc.text));
}

void PlagiarismDetector::addLabelled(const std::vector<Document>& docs) {
    for (const auto& doc : docs) addLabelledTokens(tokenize(doc.text), doc.label);
}

CheckResult PlagiarismDetector::check(const std::vector<std::string>& tokens) const {
    CheckResult r;
    r.markovSimilarity = markov_.similarity(tokens);
    r.markovFlag = r.markovSimilarity >= markovThreshold_;

    r.bayesReady = plagiarized_.get_total_tokens() > 0 && original_.get_total_tokens() > 0;
    if (r.bayesReady) {
        // Both classes use the same |V| so their Laplace denominators are comparable.
        NaiveBayesEngine engine = bayes_;
        r.bayesPlagiarizedLog = engine.log_score(plagiarized_, tokens, 0.5, vocabulary_.size() + 1);
        r.bayesOriginalLog = engine.log_score(original_, tokens, 0.5, vocabulary_.size() + 1);
        r.bayesFlag = r.bayesPlagiarizedLog > r.bayesOriginalLog;
    }
    return r;
}

Metrics computeMetrics(const std::vector<bool>& predicted, const std::vector<Label>& labels) {
    Metrics m;
    for (std::size_t i = 0; i < predicted.size() && i < labels.size(); ++i) {
        if (labels[i] == Label::Unknown) continue;
        const bool plagiarized = labels[i] == Label::Plagiarized;
        if (predicted[i] && plagiarized) ++m.truePositive;
        else if (predicted[i]) ++m.falsePositive;
        else if (plagiarized) ++m.falseNegative;
        else ++m.trueNegative;
    }
    const double total = static_cast<double>(m.labelled());
    if (total > 0) m.accuracy = (m.truePositive + m.trueNegative) / total;
    if (m.truePositive + m.falsePositive > 0)
        m.precision = static_cast<double>(m.truePositive) / (m.truePositive + m.falsePositive);
    if (m.truePositive + m.falseNegative > 0)
        m.recall = static_cast<double>(m.truePositive) / (m.truePositive + m.falseNegative);
    if (m.precision + m.recall > 0) m.f1 = 2 * m.precision * m.recall / (m.precision + m.recall);
    return m;
}

std::pair<std::vector<Document>, std::vector<Document>> stratifiedSplit(const std::vector<Document>& docs) {
    std::vector<Document> train, test;
    std::size_t seenPlagiarized = 0, seenOriginal = 0;
    for (const auto& d : docs) {
        if (d.label == Label::Unknown) continue;
        std::size_t& seen = d.label == Label::Plagiarized ? seenPlagiarized : seenOriginal;
        (seen++ % 2 == 0 ? train : test).push_back(d);
    }
    return {train, test};
}

double tuneThreshold(const std::vector<double>& similarities, const std::vector<Label>& labels) {
    auto metricsAt = [&](int step) {
        std::vector<bool> predicted;
        predicted.reserve(similarities.size());
        for (double s : similarities) predicted.push_back(s >= step / 100.0);
        return computeMetrics(predicted, labels);
    };
    double bestF1 = -1.0, bestAcc = -1.0;
    for (int step = 0; step <= 100; ++step) {
        const Metrics m = metricsAt(step);
        if (m.f1 > bestF1 || (m.f1 == bestF1 && m.accuracy > bestAcc)) {
            bestF1 = m.f1;
            bestAcc = m.accuracy;
        }
    }
    int low = -1, high = -1;
    for (int step = 0; step <= 100; ++step) {
        const Metrics m = metricsAt(step);
        if (m.f1 == bestF1 && m.accuracy == bestAcc) {
            if (low < 0) low = step;
            high = step;
        }
    }
    return low < 0 ? 0.35 : std::round((low + high) / 2.0) / 100.0;
}
