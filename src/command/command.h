#ifndef SRC_COMMAND_COMMAND_H_
#define SRC_COMMAND_COMMAND_H_

#include <string_view>

namespace sandpiper::terminal {
class Parser;
}

namespace sandpiper::command {

int exec(std::string_view command, terminal::Parser& parser);

}  // namespace sandpiper::command

#endif  // SRC_COMMAND_COMMAND_H_
