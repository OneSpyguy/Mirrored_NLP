#pragma once

#include <cstddef>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "../bayes/bayes.hpp"
#include "../bayes/frequency_map.hpp"
#include "../markov/MarkovChain.h"
#include "CorpusLoader.hpp"

// Runs both algorithms on the same tokens so they can be compared side by side.
//
//  * Markov chain (word order): trained on the SOURCE corpus. A document's score is
//    MarkovChain::similarity(), the share of its word pairs that already exist as
//    edges in the source graph. Flagged when similarity >= markovThreshold.
//  * Naive Bayes (word frequency): two FreqMaps, "plagiarized" (source documents +
//    labelled plagiarized documents) and "original" (labelled original documents).
//    Flagged when log P(plagiarized | doc) > log P(original | doc).
//
// Notation: M = tokens in the checked document, U = unique tokens stored.
struct CheckResult {
    double markovSimilarity = 0.0;
    bool markovFlag = false;
    double bayesPlagiarizedLog = 0.0;
    double bayesOriginalLog = 0.0;
    bool bayesReady = false;  // false until both Bayes classes have training data
    bool bayesFlag = false;
};

class PlagiarismDetector {
public:
    // Source documents: Markov graph + Bayes "plagiarized" class. O(total tokens) average.
    void addSources(const std::vector<Document>& sources);
    // Labelled suspicious documents: Bayes class chosen by label (Unknown skipped).
    void addLabelled(const std::vector<Document>& docs);
    // Same, from tokens already in memory (used by the typed-text menu option and tests).
    void addSourceTokens(const std::vector<std::string>& tokens);
    void addLabelledTokens(const std::vector<std::string>& tokens, Label label);

    // Score with both algorithms. O(M) average, O(M * U) worst case.
    CheckResult check(const std::vector<std::string>& tokens) const;

    void setMarkovThreshold(double t) { markovThreshold_ = t; }
    double markovThreshold() const { return markovThreshold_; }

    const MarkovChain& markov() const { return markov_; }
    const FreqMap& plagiarizedClass() const { return plagiarized_; }
    const FreqMap& originalClass() const { return original_; }
    std::size_t vocabularySize() const { return vocabulary_.size(); }
    std::size_t tokensTrained() const { return tokensTrained_; }
    std::size_t sourceDocuments() const { return sourceDocs_; }
    std::size_t labelledDocuments() const { return labelledDocs_; }

private:
    void addToClass(FreqMap& cls, const std::vector<std::string>& tokens);

    MarkovChain markov_;
    FreqMap plagiarized_;
    FreqMap original_;
    NaiveBayesEngine bayes_;
    std::unordered_set<std::string> vocabulary_;  // shared |V| for both Bayes classes
    double markovThreshold_ = 0.35;
    std::size_t tokensTrained_ = 0;
    std::size_t sourceDocs_ = 0;
    std::size_t labelledDocs_ = 0;
};

// ---- Evaluation -------------------------------------------------------------

struct Metrics {
    std::size_t truePositive = 0, falsePositive = 0, trueNegative = 0, falseNegative = 0;
    double accuracy = 0.0, precision = 0.0, recall = 0.0, f1 = 0.0;
    std::size_t labelled() const { return truePositive + falsePositive + trueNegative + falseNegative; }
};

// predicted[i] = flagged as plagiarized; labels[i] = truth. Unknown labels are skipped. O(D).
Metrics computeMetrics(const std::vector<bool>& predicted, const std::vector<Label>& labels);

// Split labelled documents 50/50 within each class (alternating), so both halves keep
// the same plagiarized/original ratio. Unknown-label documents are dropped. O(D).
std::pair<std::vector<Document>, std::vector<Document>> stratifiedSplit(const std::vector<Document>& docs);

// Pick the Markov threshold with the best F1 on `similarities` (ties: higher accuracy,
// then the midpoint of the equally good range). O(101 * D).
double tuneThreshold(const std::vector<double>& similarities, const std::vector<Label>& labels);
