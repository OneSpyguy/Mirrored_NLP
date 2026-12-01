#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>

using namespace std;

class FreqMap {
private:
    unordered_map <string, int> freq_map;
    int unique_tokens = 0;
    size_t total_tokens = 0; // FIX: running count of every token inserted (with repeats)
public:
    FreqMap();
    void insert_tokens(const vector<string>& tokens);
    int count(const string& token) const;
    int get_unique_tokens() const;
    size_t get_total_tokens() const;
    // Iteration over (token, count) pairs, e.g. to build a shared vocabulary.
    unordered_map<string, int>::const_iterator begin() const { return freq_map.begin(); }
    unordered_map<string, int>::const_iterator end() const { return freq_map.end(); }
};
