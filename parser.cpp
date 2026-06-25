#include "parser.h"

#include <sstream>

vector<string> parseCommand(const string& line) {
    vector<string> tokens;
    istringstream iss(line);
    string token;

    while (iss >> token) {
        tokens.push_back(token);
    }

    return tokens;
}