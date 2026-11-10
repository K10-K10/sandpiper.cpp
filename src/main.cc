// copyright (c) 2026 K10-K10
#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include "pty/execute.h"

std::vector<std::string> tokenize(const std::string& input) {
    std::vector<std::string> tokens;
    std::istringstream stream(input);
    std::string token;
    while (stream >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

int main() {
  std::string line;
    while (true) {
        std::cout << "myshell> " << std::flush;
        if (!std::getline(std::cin, line)) {
            break; // EOF (Ctrl+D)
        }
        auto args = tokenize(line);
        sandpiper::pty::execute(args);
    }
    return 0;
  return 0;
}
