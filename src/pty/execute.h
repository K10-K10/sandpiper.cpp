#ifndef PTY_EXECUTE_H
#define PTY_EXECUTE_H

#include <string>
#include <vector>

namespace sandpiper::pty {

std::vector<int> processes;

int execute(const std::vector<std::string>& args);
[[noreturn]] void exit(int status);
}  // namespace sandpiper::engine
#endif
