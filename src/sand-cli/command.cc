// copyright (c) 2026 K10-K10

#include "sand-cli/command.h"

#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>

#include "support/config.h"
#include "support/version.h"

int sandpiper::sand_cli::version() {
  const char* gl_ver = std::getenv("SANDPIPER_OPENGL_VERSION");
  std::string output =
      "Sandpiper " + std::string(sandpiper::support::VERSION) + "\n" +
      "Made by " + std::string(sandpiper::support::AUTH_NAME) + "\n" +
      "License: " + std::string(sandpiper::support::LICENSE) + "\n\n" +
      "BUILD\n" + "  - Build at: " + std::string(sandpiper::support::DATE) +
      " (" + std::string(sandpiper::support::COMMIT_HASH) + ")\n" +
      "  - Option: " + std::string(sandpiper::support::BUILD_OPTION) + "\n" +
      "  - Compiler: " + std::string(sandpiper::support::COMPILER) + " (" +
      std::string(sandpiper::support::CPP_STANDARD_NAME) + ")\n" +
      "  - CMake: " + std::string(sandpiper::support::CMAKE_VERSION) + "\n\n" +
      "GRAPHICS\n" + "  - OpenGL: " +
      ((gl_ver != nullptr) && (*gl_ver != 0) ? gl_ver
                         : "runtime version (available after a window "
                           "opens)") +
      "\n" + "  - GLFW: " + std::string(sandpiper::support::GLFW_VERSION) +
      "\n" + "  - GLAD: " + std::string(sandpiper::support::GLAD_VERSION) +
      "\n" +
      "  - FreeType: " + std::string(sandpiper::support::FREETYPE_VERSION);
  std::cout << output << '\n';
  return 0;
}

int sandpiper::sand_cli::help() {
  std::cout << "sand-cli provides helper commands for sandpiper.\n";
  return 0;
}

int sandpiper::sand_cli::sand_logo() { return 0; }

int sandpiper::sand_cli::read_config() {
  std::cout << sandpiper::config::format_all(sandpiper::config::load())
            << '\n';
  return 0;
}

int sandpiper::sand_cli::show_font_list() {
  std::system("fc-list :mono family file");
  return 0;
}

int sandpiper::sand_cli::exec(std::string_view input) {
  while (!input.empty() && (input.front() == ' ' || input.front() == '\t')) {
    input.remove_prefix(1);
  }
  while (!input.empty() && (input.back() == ' ' || input.back() == '\t')) {
    input.remove_suffix(1);
  }
  if (input.empty()) { return 1;
}

  const size_t space_pos = input.find_first_of(" \t");

  const std::string_view args =
      (space_pos == std::string_view::npos) ? "" : input.substr(space_pos + 1);

  if (args.empty()) {
    sandpiper::sand_cli::help();
    return 0;
  }
  if (args == "--version" || args == "-v") {
    sandpiper::sand_cli::version();
    return 0;
  }
  if (args == "--help" || args == "-h") {
    sandpiper::sand_cli::help();
    return 0;
  }
  if (args == "--show-config") {
    sandpiper::sand_cli::read_config();
    return 0;
  }
  if (args == "--list-fonts") {
    sandpiper::sand_cli::show_font_list();
    return 0;
  }     sandpiper::sand_cli::help();
    return 1;
 
}
