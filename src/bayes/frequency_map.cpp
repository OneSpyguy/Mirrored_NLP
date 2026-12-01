#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include "frequency_map.hpp"

using namespace std;


// Default Constructors
FreqMap::FreqMap() = default;

// Modifiers
// O(T) average for T tokens (one hash update each); O(T * U) worst case if every
// key collides into one bucket (U = unique tokens).
void FreqMap::insert_tokens(const vector<string>& tokens) {
    for (const string& token : tokens) {
        if (freq_map.find(token) == freq_map.end())
            unique_tokens++;
        freq_map[token]++;
        total_tokens++;
    }
}

// O(1) average, O(U) worst case.
int FreqMap::count(const string& token) const {
    auto it = freq_map.find(token);
    if (it != freq_map.end())
        return it->second;
    return 0;
}

// Getters
int FreqMap::get_unique_tokens() const {
    return unique_tokens;
}

size_t FreqMap::get_total_tokens() const {
    return total_tokens; // FIX: was freq_map.size(), which is the UNIQUE count (same as |V|)
}
