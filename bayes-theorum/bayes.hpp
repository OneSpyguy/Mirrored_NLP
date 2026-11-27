#pragma once
#include "../hash-graph/hash_table.hpp"

using namespace std;

struct BayesEngine {
    double hash_table_log_score(const HashTable& map, const vector<string>& tokens, double prior_prob = 0.5);
};