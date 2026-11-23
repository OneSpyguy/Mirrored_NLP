#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <cmath>
#include "tokenizer.hpp"

using namespace std;

vector<string> tokenize(const string& text) {
    string normalized;
    for (char c : text) { // remove punctuation
        if (!ispunct(c))
            normalized += c;
    }
    for (char& c : normalized)
        c = tolower(c);
    vector<string> tokens;
    stringstream ss(normalized);
    string word;
    while (ss >> word)
        tokens.push_back(word);
    return tokens;
}