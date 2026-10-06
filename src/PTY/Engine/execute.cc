#include "PTY/Engine/execute.h"

#include <sys/wait.h>
#include <unistd.h>

#include <iostream>
#include <string>
#include <vector>

namespace sandpiper::engine {

int execute(const std::vector<std::string>& args) {
  if (args.empty()) {
    return -1;
  }

  // Internal command handling
  if (args[0] == "exit") {
    sandpiper::engine::exit(0);  // No return
  }
  if (args[0] == "sandpiper") {
    std::cout << "Sandpiper is a terminal emulator written in C++.\n"
              << "Copyright: K10-K10 2026-10-06" << std::endl;
    return 0;
  }

  if (args[0] == "cd") {
    const char* path = args.size() > 1 ? args[1].c_str() : getenv("HOME");
    if (chdir(path) != 0) {
      perror("cd failed");
    }
    return 0;
  }

  pid_t pid = fork();
  if (pid == 0) {
    std::vector<char*> c_args;
    for (const auto& arg : args) {
      c_args.push_back(const_cast<char*>(arg.c_str()));
    }
    c_args.push_back(nullptr);

    execvp(c_args[0], c_args.data());
    perror("execvp failed");
    sandpiper::engine::exit(1);
  } else if (pid > 0) {
    int status;
    waitpid(pid, &status, 0);
    return status;
  } else {
    perror("fork failed");
  }
  return -1;
}

void exit(int status) { std::exit(status); }

}  // namespace sandpiper::engine
