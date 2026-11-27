#include "terminal/parser.h"

#include <cstdint>
#include <regex>
#include <string>
#include <string_view>

#include "terminal/screen.h"

void sandpiper::terminal::Parser::feed(const std::string_view& ptr,
                                       sandpiper::terminal::Screen& screen) {
  for (unsigned char ch : ptr) {
    if (ch == '\r') {
      screen.carriage_return();
    } else if (ch == '\n') {
      screen.new_line();
    } else if (ch == '\b' || ch == 0x7F) {
      screen.backspace();
    } else if (ch >= 0x20) {
      sandpiper::terminal::Cell c;
      c.c = ch;
      screen.put_char(c);
    }
  }
}
