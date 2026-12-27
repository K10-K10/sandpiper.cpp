#include "sand-cli/command.h"

#include <iostream>
#include <string>
#include <string_view>

#include "support/version.h"

int sandpiper::sand_cli::version() {
  std::string output =
      "Sandpiper " + std::string(sandpiper::support::VERSION) + "Made by " +
      std::string(sandpiper::support::AUTH_NAME) + "\n\r" + +"\nBUILD\n\r" +
      "  - Build at: " + std::string(sandpiper::support::DATE) + " (" +
      std::string(sandpiper::support::COMMIT_HASH) + ")";
  std::cout << output << std::endl;
  return 0;
}

int sandpiper::sand_cli::help() { return 0; }

int sandpiper::sand_cli::sand_logo() { return 0; }

bool sandpiper::sand_cli::exec(std::string_view input) {
  while (!input.empty() && (input.front() == ' ' || input.front() == '\t')) {
    input.remove_prefix(1);
  }
  while (!input.empty() && (input.back() == ' ' || input.back() == '\t')) {
    input.remove_suffix(1);
  }
  if (input.empty()) return false;

  const size_t space_pos = input.find_first_of(" \t");
  const std::string_view cmd = input.substr(0, space_pos);
  const std::string_view args =
      (space_pos == std::string_view::npos) ? "" : input.substr(space_pos + 1);

  if (cmd != "sand-cli") {
    return false;
  }
  if (args.empty()) {
    sandpiper::sand_cli::sand_logo();
    return true;
  }
  if (args == "--version" || args == "-v") {
    sandpiper::sand_cli::version();
    return true;
  } else {
    sandpiper::sand_cli::help();
    return true;
  }
}
