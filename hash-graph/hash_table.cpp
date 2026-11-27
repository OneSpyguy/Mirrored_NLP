#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include "hash_table.hpp"

using namespace std;


// Default Constructors
HashTable::HashTable() = default;

// Modifiers
void HashTable::insert_tokens(const vector<string>& tokens) {
    for (const string& token : tokens) {
        if (freq_map.find(token) == freq_map.end())
            unique_tokens++;
        freq_map[token]++;
    }
}

int HashTable::count(const string& token) const {
    auto it = freq_map.find(token);
    if (it != freq_map.end())
        return it->second;
    return 0;
}

// Getters
int HashTable::get_unique_tokens() const {
    return unique_tokens;
}

size_t HashTable::get_total_tokens() const {
    return freq_map.size();
}