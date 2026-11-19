#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>

using namespace std;

map<string, int> tokenize(const string& text) {
    string normalized;
    for (char c : text) { // remove punctuation
        if (!ispunct(c))
            normalized += c;
    }
}