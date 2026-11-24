#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include "hash_table.hpp"

using namespace std;

class HashTable {
private:
    unordered_map <string, int> freq_map;
    int unique_tokens = 0;
public:
    HashTable();
    void insert_tokens(const vector<string>& tokens);
    int count(string& token) const;
    int get_unique_tokens() const;
    size_t get_total_tokens() const;
};