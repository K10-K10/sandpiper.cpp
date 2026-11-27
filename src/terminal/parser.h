#ifndef TERMINAL_PARSER_H
#define TERMINAL_PARSER_H

#include <cstdint>
#include <string_view>

#include "terminal/screen.h"

namespace sandpiper::terminal {
class parser {
 public:
  static void feed(const std::string_view& ptr,
                   sandpiper::terminal::Screen& screen);
};
}  // namespace sandpiper::terminal

#endif
