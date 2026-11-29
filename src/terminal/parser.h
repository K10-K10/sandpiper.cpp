#ifndef TERMINAL_PARSER_H
#define TERMINAL_PARSER_H

#include <cstdint>
#include <string_view>

#include "terminal/screen.h"

namespace sandpiper::terminal {
class Parser {
 public:
  void feed(const std::string_view& ptr, sandpiper::terminal::Screen& screen);

 private:
  enum class State { NORMAL, ESC, CSI, OSC };
  State current_state_ = State::NORMAL;
  uint32_t current_bg = 0;  // continue previous #RRGGBB
  uint32_t current_fg = 0;  // continue previous #RRGGBB
  uint16_t current_flag = 0;
};
}  // namespace sandpiper::terminal

#endif
