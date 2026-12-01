#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include "bayes.hpp"

using namespace std;

// FIX: the default argument is given only in the header; repeating it here does not compile.
// O(M) average for a document of M tokens (one O(1) hash lookup per token);
// O(M * U) worst case if every lookup scans one full bucket.
double NaiveBayesEngine::log_score(const FreqMap& map, const vector<string>& tokens, double balanced_prob,
                                   size_t vocab_size) {
    if (tokens.empty()) return 0.0;
    size_t N = map.get_total_tokens(); // N -> total tokens seen for this class
    size_t V = vocab_size > 0 ? vocab_size : map.get_unique_tokens(); // |V| -> vocabulary size
    double denominator = double(N + V); // compute laplace denominator (N + V)
    double log_prob = log(balanced_prob); // initialize probability product (log-sum) with the prior
    // FIX: loop over the DOCUMENT's tokens. The old loop walked the training map, so every
    // document received the same score regardless of its text.
    for (const string& token : tokens) { // O(M)
        int word_count = map.count(token);
        double token_prob = double(word_count + 1) / denominator; // laplace-smoothed P(token | C)
        log_prob += log(token_prob); // add token's probability to the running log-sum
    }
    return log_prob; // return total log probability
}
