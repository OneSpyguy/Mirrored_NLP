#include <iostream>
#include <string>
#include <sstream>
#include "../bayes-theorum/frequency_map.cpp"
#include "../bayes-theorum/tokenizer.hpp"

using namespace std;

int main() {
    cout << "Welcome to the Mirrored NLP Plaigarism Checker!";
    cout << "\n1.) Train algorithms\n2.) Check a document\n3.) Check an input";
    int input;
    cin >> input;
    if (input == 1) {
        string filepath;
        cin >> filepath;
        vector<string> tokens = fetch_file(filepath);
        // Some additional code to store weights for different words in both data structures goes here
    }
    else if (input == 2) {
        string filepath;
        cin >> filepath;
        vector<string> tokens = fetch_file(filepath);
    }
    else if (input == 3) {
        string user_text;
        getline(cin, user_text);
        tokenize(user_text);
    }
    // return total tokens when using hashmap to ensure it's over the 100,000 input lower limit
}