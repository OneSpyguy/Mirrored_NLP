#pragma once
#include "frequency_map.hpp"

using namespace std;

struct NaiveBayesEngine {
    // log P(class) + sum over document tokens of log P(token | class), Laplace-smoothed.
    // vocab_size: |V| shared by every class being compared. Pass 0 to use this
    // map's own unique-token count.
    double log_score(const FreqMap& map, const vector<string>& tokens, double prior_prob = 0.5,
                     size_t vocab_size = 0);
};
