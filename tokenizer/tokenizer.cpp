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
    for (char c : text) { // remove punctuation loop
        if (!ispunct(c))
            normalized += c;
    }
    for (char& c : normalized) // lowercase characters loop
        c = tolower(c);
    vector<string> tokens;
    stringstream ss(normalized);
    string word;
    while (ss >> word) // extract words from stringstream and place in tokens
        tokens.push_back(word);
    return tokens;
}

vector<string> fetch_file(const string& file_path) {
    ifstream input_file(file_path);
    if (!input_file.is_open()) {
        cerr << "[Error] File \"" << file_path << "\" did not open" << endl;
        return {};
    }
    stringstream buffer;
    buffer << input_file.rdbuf(); // takes in character stream buffer of a file
    input_file.close();
    return tokenize(buffer.str()); // converts all file text to string objects and passes it to tokenize()
}

vector<string> fetch_input(const string& input) {
    tokenize(input);
}