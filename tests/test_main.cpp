// Self-contained tests (no framework needed). Build and run: make test

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include "../src/bayes/bayes.hpp"
#include "../src/bayes/frequency_map.hpp"
#include "../src/detector/CorpusLoader.hpp"
#include "../src/detector/Detector.hpp"
#include "../src/markov/MarkovChain.h"
#include "../src/tokenizer/tokenizer.hpp"

using namespace std;

namespace {
int checks = 0, failures = 0;
void check(bool ok, const string& what) {
    ++checks;
    if (!ok) {
        ++failures;
        cerr << "FAIL: " << what << '\n';
    }
}
bool near(double a, double b) { return fabs(a - b) < 1e-9; }
}  // namespace

int main() {
    // ---- Tokenizer ----
    {
        const vector<string> expected = {"the", "cats", "hat", "is", "red", "42"};
        check(tokenize("The cat's HAT -- is red, 42!") == expected, "tokenize strips punctuation and lowercases");
        check(tokenize("  ...  ").empty(), "punctuation-only text gives no tokens");
        check(fetch_input("Hello, World") == vector<string>({"hello", "world"}), "fetch_input returns tokens");
        check(fetch_file("does/not/exist.txt").empty(), "missing file gives no tokens");
        check(fetch_file("data/sample/source/source-document00001.txt").size() > 50, "fetch_file reads a sample file");
    }

    // ---- FreqMap ----
    {
        FreqMap f;
        f.insert_tokens({"a", "b", "a", "c", "a"});
        check(f.count("a") == 3 && f.count("b") == 1 && f.count("z") == 0, "FreqMap counts");
        check(f.get_unique_tokens() == 3, "FreqMap unique tokens");
        check(f.get_total_tokens() == 5, "FreqMap total tokens counts repeats");
    }

    // ---- Naive Bayes ----
    {
        FreqMap f;
        f.insert_tokens({"a", "b", "a", "c", "a"});  // N = 5, V = 3
        NaiveBayesEngine nb;
        // log 0.5 + log((3+1)/8) + log((1+1)/8)
        const double expected = log(0.5) + log(4.0 / 8.0) + log(2.0 / 8.0);
        check(near(nb.log_score(f, {"a", "b"}), expected), "log_score matches hand calculation");
        check(nb.log_score(f, {"a", "a"}) > nb.log_score(f, {"z", "z"}), "known words score higher than unknown");
        check(nb.log_score(f, {"a"}) != nb.log_score(f, {"b"}), "score depends on the document");
        check(near(nb.log_score(f, {}), 0.0), "empty document scores 0");
        vector<string> longDoc(100000, "zzz");
        check(isfinite(nb.log_score(f, longDoc)), "100k-token document does not underflow");
        check(near(nb.log_score(f, {"z"}, 0.5, 10), log(0.5) + log(1.0 / 15.0)), "shared vocab size is used");
    }

    // ---- Markov chain ----
    {
        MarkovChain m;
        m.addSource({"a", "b", "a", "b", "a", "c"});
        check(m.edgeWeight("a", "b") == 2 && m.edgeWeight("a", "c") == 1, "edge weights");
        check(m.hasEdge("b", "a") && !m.hasEdge("c", "a"), "hasEdge");
        check(m.getVertexCount() == 3 && m.getEdgeCount() == 3, "vertex and edge counts");
        check(near(m.transitionProbability("a", "b"), 2.0 / 3.0), "transition probability");
        check(near(m.similarity({"a", "b", "a", "c"}), 1.0), "copied text has similarity 1");
        check(near(m.similarity({"x", "y", "z"}), 0.0), "unrelated text has similarity 0");
    }

    // ---- Detector: both algorithms on the same text ----
    {
        PlagiarismDetector d;
        d.addSourceTokens(tokenize("the quick brown fox jumps over the lazy dog near the river bank"));
        d.addLabelledTokens(tokenize("my grandmother grew tomatoes and beans in her small garden"), Label::Original);
        d.setMarkovThreshold(0.5);
        const CheckResult copy = d.check(tokenize("the quick brown fox jumps over the lazy dog"));
        const CheckResult own = d.check(tokenize("she grew beans in her garden"));
        check(copy.markovFlag && !own.markovFlag, "Markov flags the copy only");
        check(copy.bayesReady && copy.bayesFlag && !own.bayesFlag, "Bayes flags the copy only");
        check(d.tokensTrained() == 23, "token count across both classes");

        PlagiarismDetector sourcesOnly;
        sourcesOnly.addSourceTokens(tokenize("alpha beta gamma"));
        check(!sourcesOnly.check(tokenize("alpha beta")).bayesReady, "Bayes waits for an original class");
    }

    // ---- Evaluation helpers ----
    {
        const vector<Label> labels = {Label::Plagiarized, Label::Plagiarized, Label::Original, Label::Original};
        const Metrics m = computeMetrics({true, false, false, true}, labels);
        check(m.truePositive == 1 && m.falseNegative == 1 && m.trueNegative == 1 && m.falsePositive == 1, "confusion matrix");
        check(near(m.accuracy, 0.5) && near(m.f1, 0.5), "accuracy and F1");
        const double t = tuneThreshold({0.9, 0.8, 0.1, 0.0}, labels);
        check(t > 0.1 && t <= 0.8, "tuned threshold separates the classes");
    }

    // ---- Loader + split on the bundled sample corpus ----
    {
        const auto docs = loadDocuments("data/sample/suspicious");
        size_t plag = 0;
        for (const auto& d : docs) plag += d.label == Label::Plagiarized;
        check(docs.size() == 12 && plag == 6, "sample corpus: 12 labelled documents, 6 plagiarized");
        const auto [train, test] = stratifiedSplit(docs);
        size_t trainPlag = 0;
        for (const auto& d : train) trainPlag += d.label == Label::Plagiarized;
        check(train.size() == 6 && test.size() == 6 && trainPlag == 3, "stratified 50/50 split");
        check(loadDocuments("data/sample/source", 2).size() == 2, "maxDocs limits loading");
    }

    cout << (checks - failures) << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
