#pragma once

// Shared timing framework. Header-only and independent of either algorithm, so the
// Markov chain and the Bayes engine write rows into the same CSV format. The
// plotting script (scripts/plot_results.py) draws one line per algorithm+phase.
//
// Usage:
//   bench::TimingTable table;
//   double us = bench::averageMicros([&] { model.train(tokens); }, 5);
//   table.add("bayes", "train", tokens.size(), us, 5);
//   table.writeCsv("results/timing.csv");

#include <chrono>
#include <cstddef>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace bench {

struct TimingRow {
    std::string algorithm;     // e.g. "markov_k2", "bayes"
    std::string phase;         // e.g. "train", "score"
    std::size_t inputTokens;   // input size n for the Big-O plot
    double microseconds;       // mean time per repetition
    std::size_t repetitions;
};

// Run fn() `reps` times and return the mean wall-clock time in microseconds.
// Use a fresh object inside fn when the operation mutates state (e.g. training),
// otherwise later repetitions measure a different amount of work.
template <typename Fn>
double averageMicros(Fn&& fn, std::size_t reps = 3) {
    if (reps == 0) reps = 1;
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    for (std::size_t i = 0; i < reps; ++i) fn();
    const auto end = Clock::now();
    const double total = std::chrono::duration<double, std::micro>(end - start).count();
    return total / static_cast<double>(reps);
}

class TimingTable {
public:
    void add(const std::string& algorithm, const std::string& phase, std::size_t inputTokens,
             double microseconds, std::size_t repetitions) {
        rows_.push_back({algorithm, phase, inputTokens, microseconds, repetitions});
    }

    const std::vector<TimingRow>& rows() const { return rows_; }

    // append = true adds rows to an existing file (header written only if new/empty),
    // so each algorithm's benchmark can run separately and share one CSV.
    void writeCsv(const std::string& path, bool append = false) const {
        bool needHeader = true;
        if (append) {
            std::ifstream probe(path);
            needHeader = !probe.good() || probe.peek() == std::ifstream::traits_type::eof();
        }
        std::ofstream out(path, append ? std::ios::app : std::ios::trunc);
        if (!out) throw std::runtime_error("could not write " + path);
        if (needHeader) out << "algorithm,phase,input_tokens,microseconds,repetitions\n";
        for (const auto& r : rows_) {
            out << r.algorithm << ',' << r.phase << ',' << r.inputTokens << ',' << r.microseconds << ','
                << r.repetitions << '\n';
        }
    }

private:
    std::vector<TimingRow> rows_;
};

}  // namespace bench

