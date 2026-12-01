#pragma once
#include "frequency_map.hpp"

using namespace std;

struct NaiveBayesEngine {
    double log_score(const FreqMap& map, const vector<string>& tokens, double balanced_prob = 0.5);
};