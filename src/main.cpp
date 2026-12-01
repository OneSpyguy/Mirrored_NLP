// Mirrored NLP plagiarism checker.
//
// Interactive menu:      ./mirrored_nlp
// Scripted evaluation:   ./mirrored_nlp --evaluate SOURCE_DIR SUSPICIOUS_DIR [--max-docs N]
// Scripted benchmark:    ./mirrored_nlp --benchmark [--source DIR] [--out results/timing.csv]

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "bayes/bayes.hpp"
#include "bayes/frequency_map.hpp"
#include "detector/Benchmark.hpp"
#include "detector/CorpusLoader.hpp"
#include "detector/Detector.hpp"
#include "markov/MarkovChain.h"
#include "tokenizer/tokenizer.hpp"

using namespace std;

namespace {

using Clock = chrono::steady_clock;
double msSince(Clock::time_point t0) { return chrono::duration<double, milli>(Clock::now() - t0).count(); }

string prompt(const string& question) {
    cout << question;
    string line;
    getline(cin, line);
    return line;
}

void printResult(const CheckResult& r, double threshold) {
    cout << fixed << setprecision(3) << "\n  Markov chain : similarity " << r.markovSimilarity << " (threshold "
         << setprecision(2) << threshold << ") -> " << (r.markovFlag ? "PLAGIARIZED" : "original") << '\n';
    if (r.bayesReady) {
        cout << setprecision(1) << "  Naive Bayes  : log P(plagiarized) " << r.bayesPlagiarizedLog
             << " vs log P(original) " << r.bayesOriginalLog << " -> "
             << (r.bayesFlag ? "PLAGIARIZED" : "original") << '\n';
    } else {
        cout << "  Naive Bayes  : needs labelled original documents (train with a suspicious folder)\n";
    }
}

void printStats(const PlagiarismDetector& d) {
    cout << "\n  Source documents      : " << d.sourceDocuments() << "\n  Labelled documents    : "
         << d.labelledDocuments() << "\n  Tokens trained        : " << d.tokensTrained()
         << "\n  Markov vertices/edges : " << d.markov().getVertexCount() << " / " << d.markov().getEdgeCount()
         << "\n  Bayes vocabulary |V|  : " << d.vocabularySize() << "\n  Bayes class tokens    : plagiarized "
         << d.plagiarizedClass().get_total_tokens() << ", original " << d.originalClass().get_total_tokens()
         << '\n';
}

void printMetricsRow(const string& name, const Metrics& m) {
    cout << "  " << left << setw(14) << name << right << fixed << setprecision(3) << setw(10) << m.accuracy
         << setw(11) << m.precision << setw(9) << m.recall << setw(8) << m.f1 << "     TP " << m.truePositive
         << " FP " << m.falsePositive << " TN " << m.trueNegative << " FN " << m.falseNegative << '\n';
}

// Train on sources + half the labelled suspicious docs, tune the Markov threshold on that
// half, then score the other half with both algorithms.
int evaluate(const string& sourceDir, const string& suspiciousDir, size_t maxDocs, const string& csvPath) {
    auto t0 = Clock::now();
    const auto sources = loadDocuments(sourceDir, maxDocs);
    const auto suspicious = loadDocuments(suspiciousDir, maxDocs);
    const auto [train, test] = stratifiedSplit(suspicious);
    cout << "Loaded " << sources.size() << " source and " << suspicious.size() << " suspicious documents in "
         << fixed << setprecision(1) << msSince(t0) << " ms (" << train.size() << " labelled for training, "
         << test.size() << " for testing)\n";
    if (test.empty()) {
        cout << "No labelled suspicious documents found (.xml files next to the .txt files).\n";
        return 1;
    }

    PlagiarismDetector detector;
    t0 = Clock::now();
    detector.addSources(sources);
    const double markovTrainMs = msSince(t0);
    t0 = Clock::now();
    detector.addLabelled(train);
    const double labelledMs = msSince(t0);

    vector<double> trainSims;
    vector<Label> trainLabels;
    for (const auto& d : train) {
        trainSims.push_back(detector.markov().similarity(tokenize(d.text)));
        trainLabels.push_back(d.label);
    }
    detector.setMarkovThreshold(tuneThreshold(trainSims, trainLabels));
    printStats(detector);
    cout << "  Training time         : " << setprecision(1) << markovTrainMs + labelledMs << " ms\n";

    vector<CheckResult> results;
    vector<bool> markovPred, bayesPred;
    vector<Label> labels;
    double markovMs = 0, bayesMs = 0;
    for (const auto& d : test) {
        const auto tokens = tokenize(d.text);
        auto a = Clock::now();
        detector.markov().similarity(tokens);
        markovMs += msSince(a);
        a = Clock::now();
        const CheckResult r = detector.check(tokens);
        bayesMs += msSince(a);  // check() runs both; the Markov part is tiny next to Bayes
        results.push_back(r);
        markovPred.push_back(r.markovFlag);
        bayesPred.push_back(r.bayesFlag);
        labels.push_back(d.label);
    }

    cout << "\nTest set: " << test.size() << " documents   (Markov threshold tuned on training half: "
         << setprecision(2) << detector.markovThreshold() << ")\n\n  " << left << setw(14) << "algorithm"
         << right << setw(10) << "accuracy" << setw(11) << "precision" << setw(9) << "recall" << setw(8)
         << "F1" << '\n';
    printMetricsRow("Markov chain", computeMetrics(markovPred, labels));
    if (detector.originalClass().get_total_tokens() > 0) printMetricsRow("Naive Bayes", computeMetrics(bayesPred, labels));
    cout << setprecision(2) << "\n  Scoring time: Markov " << markovMs << " ms, both algorithms " << bayesMs << " ms\n";

    if (!csvPath.empty()) {
        const auto parent = filesystem::path(csvPath).parent_path();
        if (!parent.empty()) filesystem::create_directories(parent);
        ofstream out(csvPath);
        out << "document,label,coverage,markov_flag,bayes_plagiarized_log,bayes_original_log,bayes_flag\n";
        for (size_t i = 0; i < test.size(); ++i)
            out << test[i].name << ',' << labelName(test[i].label) << ',' << results[i].markovSimilarity << ','
                << results[i].markovFlag << ',' << results[i].bayesPlagiarizedLog << ','
                << results[i].bayesOriginalLog << ',' << results[i].bayesFlag << '\n';
        cout << "  Per-document scores written to " << csvPath << '\n';
    }
    return 0;
}

// Zipf-distributed synthetic words (realistic mix of common and rare tokens), fixed seed.
vector<string> syntheticTokens(size_t n, size_t vocab, unsigned seed) {
    vector<double> weights(vocab);
    for (size_t i = 0; i < vocab; ++i) weights[i] = 1.0 / double(i + 1);
    discrete_distribution<size_t> pick(weights.begin(), weights.end());
    mt19937 rng(seed);
    vector<string> tokens;
    tokens.reserve(n);
    for (size_t i = 0; i < n; ++i) tokens.push_back("w" + to_string(pick(rng)));
    return tokens;
}

int benchmark(const string& sourceDir, const string& outPath, size_t reps) {
    vector<string> pool, probe;
    if (!sourceDir.empty()) {
        for (const auto& doc : loadDocuments(sourceDir)) {
            const auto t = tokenize(doc.text);
            pool.insert(pool.end(), t.begin(), t.end());
        }
        probe.assign(pool.begin() + pool.size() / 2, pool.end());
        pool.resize(pool.size() / 2);
        cout << "Real corpus: " << pool.size() << " training tokens available\n";
    } else {
        pool = syntheticTokens(500000, 5000, 42);
        probe = syntheticTokens(500000, 5000, 7);
    }

    const vector<size_t> sizes = {1000, 2500, 5000, 10000, 25000, 50000, 100000, 250000, 500000};
    bench::TimingTable table;
    NaiveBayesEngine engine;
    for (size_t n : sizes) {
        if (n > pool.size() || n > probe.size()) break;
        const vector<string> trainSlice(pool.begin(), pool.begin() + n);
        const vector<string> scoreSlice(probe.begin(), probe.begin() + n);

        // Fresh structure every repetition so each rep does identical work.
        const double mTrain = bench::averageMicros([&] { MarkovChain m; m.addSource(trainSlice); }, reps);
        const double bTrain = bench::averageMicros([&] { FreqMap f; f.insert_tokens(trainSlice); }, reps);

        MarkovChain markov;
        markov.addSource(trainSlice);
        FreqMap freq;
        freq.insert_tokens(trainSlice);
        volatile double sink = 0;  // keeps the optimiser from deleting the timed calls
        const double mScore = bench::averageMicros([&] { sink = sink + markov.similarity(scoreSlice); }, reps);
        const double bScore = bench::averageMicros([&] { sink = sink + engine.log_score(freq, scoreSlice); }, reps);

        table.add("markov_chain", "train", n, mTrain, reps);
        table.add("naive_bayes", "train", n, bTrain, reps);
        table.add("markov_chain", "score", n, mScore, reps);
        table.add("naive_bayes", "score", n, bScore, reps);
        cout << "n=" << setw(7) << n << fixed << setprecision(2) << "   train ms: markov " << setw(8)
             << mTrain / 1000 << "  bayes " << setw(8) << bTrain / 1000 << "   score ms: markov " << setw(8)
             << mScore / 1000 << "  bayes " << setw(8) << bScore / 1000 << '\n';
    }

    const auto parent = filesystem::path(outPath).parent_path();
    if (!parent.empty()) filesystem::create_directories(parent);
    table.writeCsv(outPath);
    cout << "Wrote " << table.rows().size() << " rows to " << outPath
         << "\nPlot with: python scripts/plot_results.py " << outPath << '\n';
    return 0;
}

int menu() {
    PlagiarismDetector detector;
    cout << "Welcome to the Mirrored NLP Plagiarism Checker!\n";
    while (true) {
        cout << "\n1.) Train algorithms (source folder + optional labelled suspicious folder)"
                "\n2.) Check a document\n3.) Check an input (typed text)"
                "\n4.) Evaluate both algorithms on a labelled corpus"
                "\n5.) Run timing benchmark\n6.) Show model statistics\n0.) Exit\n";
        const string choice = prompt("Choice: ");
        try {
            if (choice == "1") {
                const string src = prompt("Source document folder (e.g. data/sample/source): ");
                const string lab = prompt("Labelled suspicious folder (Enter to skip): ");
                auto t0 = Clock::now();
                detector.addSources(loadDocuments(src));
                if (!lab.empty()) detector.addLabelled(loadDocuments(lab));
                cout << "Trained in " << fixed << setprecision(1) << msSince(t0) << " ms";
                printStats(detector);
            } else if (choice == "2" || choice == "3") {
                if (detector.sourceDocuments() == 0) {
                    cout << "Train first (option 1).\n";
                    continue;
                }
                const vector<string> tokens = choice == "2" ? fetch_file(prompt("Path to document: "))
                                                            : fetch_input(prompt("Text to check: "));
                if (tokens.empty()) continue;
                auto t0 = Clock::now();
                const CheckResult r = detector.check(tokens);
                printResult(r, detector.markovThreshold());
                cout << "  (" << tokens.size() << " tokens scored in " << setprecision(3) << msSince(t0) << " ms)\n";
            } else if (choice == "4") {
                const string src = prompt("Source document folder: ");
                const string sus = prompt("Labelled suspicious folder: ");
                evaluate(src, sus, 0, "results/scores.csv");
            } else if (choice == "5") {
                benchmark("", "results/timing.csv", 3);
            } else if (choice == "6") {
                printStats(detector);
            } else if (choice == "0" || cin.eof()) {
                return 0;
            } else {
                cout << "Please choose 0-6.\n";
            }
        } catch (const exception& e) {
            cout << "[Error] " << e.what() << '\n';
        }
    }
}

}  // namespace

int main(int argc, char** argv) {
    vector<string> args(argv + 1, argv + argc);
    try {
        if (!args.empty() && args[0] == "--evaluate") {
            if (args.size() < 3) {
                cerr << "Usage: mirrored_nlp --evaluate SOURCE_DIR SUSPICIOUS_DIR [--max-docs N] [--csv PATH]\n";
                return 1;
            }
            size_t maxDocs = 0;
            string csv = "results/scores.csv";
            for (size_t i = 3; i + 1 < args.size(); i += 2) {
                if (args[i] == "--max-docs") maxDocs = stoul(args[i + 1]);
                else if (args[i] == "--csv") csv = args[i + 1];
            }
            return evaluate(args[1], args[2], maxDocs, csv);
        }
        if (!args.empty() && args[0] == "--benchmark") {
            string source, out = "results/timing.csv";
            size_t reps = 3;
            for (size_t i = 1; i + 1 < args.size(); i += 2) {
                if (args[i] == "--source") source = args[i + 1];
                else if (args[i] == "--out") out = args[i + 1];
                else if (args[i] == "--reps") reps = stoul(args[i + 1]);
            }
            return benchmark(source, out, reps);
        }
        if (!args.empty()) {
            cerr << "Unknown option " << args[0] << ". Run with no arguments for the menu.\n";
            return 1;
        }
        return menu();
    } catch (const exception& e) {
        cerr << "[Error] " << e.what() << '\n';
        return 1;
    }
}
