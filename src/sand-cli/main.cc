// copyright (c) 2026 K10-K10

#include <iostream>
#include <string>

#include "sand-cli/command.h"

int main(int argc, char* argv[]) {
  std::string input = "sand-cli";
  for (int i = 1; i < argc; ++i) {
    input += ' ';
    input += argv[i];
  }
  return sandpiper::sand_cli::exec(input);
}
