#ifndef TERMINAL_PARSER_H
#define TERMINAL_PARSER_H

#include <cstdint>
#include <string_view>

#include "terminal/screen.h"

namespace sandpiper::terminal {
class parser {
 public:
  void feed(const char* ptr, size_t size, sandpiper::terminal::Screen& screen);
}
}  // namespace sandpiper::terminal

#endif
