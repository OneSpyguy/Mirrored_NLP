#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>

using namespace std;

class FreqMap {
private:
    int unique_tokens = 0;
public:
    unordered_map <string, int> freq_map;
    FreqMap();
    void insert_tokens(const vector<string>& tokens);
    int count(const string& token) const;
    int get_unique_tokens() const;
    size_t get_total_tokens() const;
};