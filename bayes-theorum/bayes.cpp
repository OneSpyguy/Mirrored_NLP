#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include "../hash-graph/hash_table.hpp"
#include "bayes.hpp"

using namespace std;

struct BayesEngine {
    double hash_table_log_score(const HashTable& map, vector<string> tokens, double prior_prob = 0.5) {
        if (tokens.empty()) return 0.0;
        int total_words = map.get_total_tokens(); // N -> total data point input
        size_t vocab_size = map.get_unique_tokens(); // |V| -> # of vertices in hash table graph
        double denominator = double(total_words + vocab_size);
        double log_prob = log(prior_prob);
        for (string token : tokens) {
            int word_count = map.count(token);
            double p_token = double(word_count + 1) / denominator;
            log_prob += log(p_token);
        }
        return log_prob;
    }
};