#pragma once
#include <string>
#include <vector>

using namespace std;

vector<string> tokenize(const string& text);

vector<string> fetch_file(const string& file_path);

vector<string> fetch_input(const string& input);
