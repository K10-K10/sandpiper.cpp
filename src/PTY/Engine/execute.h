#ifndef PTY_ENGINE_EXECUTE_H
#define PTY_ENGINE_EXECUTE_H

#include <string>
#include <vector>

namespace sandpiper::engine {
int execute(const std::vector<std::string>& args);
[[noreturn]] void exit(int status);
}  // namespace sandpiper::engine
#endif
