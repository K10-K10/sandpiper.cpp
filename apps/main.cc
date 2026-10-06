#include <sys/wait.h>
#include <unistd.h>

#include <csignal>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "PTY/Engine/execute.h"

std::vector<std::string> tokenize(const std::string& input) {
  std::vector<std::string> tokens;
  std::istringstream stream(input);
  std::string token;
  while (stream >> token) {
    tokens.push_back(token);
  }
  return tokens;
}

void signal_handler(int signum) { sandpiper::engine::exit(1); }

int main() {
  std::signal(SIGINT, signal_handler);
  std::string line;
  while (true) {
    std::cout << "myshell> " << std::flush;
    if (!std::getline(std::cin, line)) {
      break;  // EOF (Ctrl+D)
    }
    auto args = tokenize(line);
    sandpiper::engine::execute(args);
  }
  return 0;
}
