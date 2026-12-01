#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include "bayes.hpp"

using namespace std;

double NaiveBayesEngine::log_score(const FreqMap& map, const vector<string>& tokens, double balanced_prob = 0.5) {
    if (tokens.empty()) return 0.0;
    int N = map.get_total_tokens(); // N -> total data point input
    size_t V = map.get_unique_tokens(); // |V| -> # of vertices in hash table graph
    double denominator = double(N + V); // compute laplace denominator (N + V)
    double log_prob = log(balanced_prob); // initialize probability product (log-sum) with 50/50
    for (auto it = map.freq_map.begin(); it != map.freq_map.end(); it++) { // O(|V|)
        int word_count = map.count(it->first);
        double token_prob = double(word_count + 1) / denominator; //calculate laplace-smoothed token probability -> P(token | C)
        log_prob += log(token_prob); // add token's probability to the running probability product (log-sum)
    }
    return log_prob; // return total probability
}