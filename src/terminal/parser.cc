// copyright (c) 2026 K10-K10

#include "terminal/parser.h"

#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

#include "support/logger/logger.h"
#include "terminal/screen.h"
#include "ui/style.h"

namespace sandpiper::terminal::parser_regex {}

std::vector<uint16_t> values;

std::string escape_raw_bytes(std::string_view sv) {
  // for debug.
  std::string out;
  out.reserve(sv.size() * 2);

  for (unsigned char ch : sv) {
    switch (ch) {
      case '\x1b':
        out += "\\x1b";
        break;
      case '\r':
        out += "\\r";
        break;
      case '\n':
        out += "\\n";
        break;
      case '\t':
        out += "\\t";
        break;
      case '\b':
        out += "\\b";
        break;
      case '\0':
        out += "\\0";
        break;
      case '\\':
        out += "\\\\";
        break;
      default:
        if (ch < 0x20 || ch == 0x7F) {
          char buf[8];
          std::snprintf(buf, sizeof(buf), "\\x%02X", ch);
          out += buf;
        } else {
          out.push_back(static_cast<char>(ch));
        }
        break;
    }
  }
  return out;
}

void sandpiper::terminal::Parser::feed(const std::string_view& ptr) {
  sandpiper::support::log.debug << "Feeded string: " << escape_raw_bytes(ptr)
                                << std::endl;
  for (unsigned char ch : ptr) {
    switch (this->current_state_) {
      case sandpiper::terminal::parser::State::NORMAL:
        if (ch == '\r') {
          screen_.carriage_return();
        } else if (ch == '\n') {
          screen_.new_line();
        } else if (ch == '\b' || ch == 0x7F) {
          screen_.backspace();
        } else if (ch == '\x1B') {
          current_state_ = sandpiper::terminal::parser::State::ESC;
        } else if (ch >= 0x20) {
          sandpiper::terminal::Cell c{ch, this->current_bg, this->current_fg,
                                      this->current_flag};
          screen_.put_char(c);
        }
        break;
      case sandpiper::terminal::parser::State::ESC:
        if (ch == '[') {
          current_state_ = sandpiper::terminal::parser::State::CSI;
          current_value_ = 0;
          has_current_value_ = false;
          values.clear();
          values = {};
        } else if (ch == ']') {
          // current_state_ = sandpiper::terminal::parser::State::OSC;
        } else {
          current_state_ = sandpiper::terminal::parser::State::NORMAL;
        }
        break;
      case sandpiper::terminal::parser::State::CSI:
        if (ch >= '0' && ch <= '9') {
          const std::uint16_t digit = ch - '0';
          if (current_value_ <= (UINT16_MAX - digit) / 10) {
            current_value_ = current_value_ * 10 + digit;
          } else {
            current_value_ = UINT16_MAX;
          }
        } else if (ch == ';') {
          values.push_back(current_value_);
          current_value_ = 0;
        } else if (ch >= 0x40 && ch <= 0x7E) {
          values.push_back(current_value_);
          this->handle_CSI(ch, values);
          current_state_ = sandpiper::terminal::parser::State::NORMAL;
          current_value_ = 0;
          values.clear();
        }
        break;
      case sandpiper::terminal::parser::State::OSC:
        break;
      default:
        break;
    }
  }
}

void sandpiper::terminal::Parser::handle_CSI(
    unsigned char command, const std::vector<std::uint16_t>& values) {
  switch (command) {
    // Cursor moving BEGIN
    case 'A':
      this->screen_.move_cursor_rel(0, -values[0]);
      break;
    case 'B':
      this->screen_.move_cursor_rel(0, values[0]);
      break;
    case 'C':
      this->screen_.move_cursor_rel(-values[0], 0);
      break;
    case 'D':
      this->screen_.move_cursor_rel(values[0], 0);
      break;
    case 'E':
      this->screen_.move_cursor_rel(0, values[0]);
      this->screen_.move_hol();
      break;
    case 'F':
      this->screen_.move_cursor_rel(0, -values[0]);
      this->screen_.move_hol();
      break;
    case 'G':
      this->screen_.move_cursor(values[0], this->screen_.cursor_y());
      break;
    case 'H':
    case 'f':
      this->screen_.move_cursor(values[1], values[0]);
      break;
    // Cursor moving END

    // Scrolling BEGIN
    case 'S':
      this->screen_.scroll_up(values.empty() || values[0] == 0 ? 1 : values[0]);
      break;
    case 'T':
      this->screen_.scroll_down(values.empty() || values[0] == 0 ? 1
                                                                 : values[0]);
      break;
    // Scrolling END

    // Erase BEGIN
    case 'J':
      if (values.empty() || values[0] == 0) {
        this->screen_.clear_screen(0);
      } else if (values[0] == 1) {
        this->screen_.clear_screen(1);
      } else if (values[0] == 2) {
        this->screen_.clear_screen(2);
      } else {
        support::log.warning << "Parser: syntax error. 'J' args:" << values[0]
                             << std::endl;
        break;
      }
      break;

    case 'K':
      if (values.empty() || values[0] == 0) {
        this->screen_.clear_line(0);
      } else if (values[0] == 1) {
        this->screen_.clear_line(1);
      } else if (values[0] == 2) {
        this->screen_.clear_line(2);
      } else {
        support::log.warning << "Parser: syntax error. 'K' args:" << values[0]
                             << std::endl;
      }
      break;
    // Erase END

    // Style BEGIN
    case 'm':
      if (values[0] == 0) {
        this->current_bg = 0;
        this->current_fg = 0;
        this->current_flag = 0;
      } else if (values[0] == 1) {
        this->current_flag |= sandpiper::terminal::CellFlags::BOLD;
      } else if (values[0] == 2) {
        this->current_flag |= sandpiper::terminal::CellFlags::FAINT;
      } else if (values[0] == 3) {
        this->current_flag |= sandpiper::terminal::CellFlags::ITALIC;
      } else if (values[0] == 4) {
        this->current_flag |= sandpiper::terminal::CellFlags::UNDERLINE;
      } else if (values[0] == 5) {
        this->current_flag |= sandpiper::terminal::CellFlags::SLOW_BLINK;
      } else if (values[0] == 6) {
        this->current_flag |= sandpiper::terminal::CellFlags::FAST_BLINK;
      } else if (values[0] == 7) {
        this->current_flag |= sandpiper::terminal::CellFlags::REVERSE;
      } else if (values[0] == 8) {
        this->current_flag |= sandpiper::terminal::CellFlags::STRIKETHROUGH;
      } else if (values[0] == 9) {
        this->current_flag |= sandpiper::terminal::CellFlags::WRAP;
      } else if (values[0] == 21) {
        this->current_flag &= ~sandpiper::terminal::CellFlags::BOLD;
      } else if (values[0] == 22) {
        this->current_flag &= ~sandpiper::terminal::CellFlags::FAINT;
      } else if (values[0] == 23) {
        this->current_flag &= ~sandpiper::terminal::CellFlags::ITALIC;
      } else if (values[0] == 24) {
        this->current_flag &= ~sandpiper::terminal::CellFlags::UNDERLINE;
      } else if (values[0] == 25) {
        this->current_flag &= ~sandpiper::terminal::CellFlags::SLOW_BLINK;
      } else if (values[0] == 26) {
        this->current_flag &= ~sandpiper::terminal::CellFlags::FAST_BLINK;
      } else if (values[0] == 27) {
        this->current_flag &= ~sandpiper::terminal::CellFlags::REVERSE;
      } else if (values[0] == 28) {
        this->current_flag &= ~sandpiper::terminal::CellFlags::STRIKETHROUGH;
      } else if (values[0] == 29) {
        this->current_flag &= ~sandpiper::terminal::CellFlags::WRAP;
      } else if (30 <= values[0] && values[0] <= 37) {
        this->current_fg =
            sandpiper::ui::style::user_base_colour.at(values[0] - 30);
      } else if (90 <= values[0] && values[0] <= 97) {
        this->current_fg =
            sandpiper::ui::style::user_base_colour.at(values[0] - 90);
      } else if (values[0] == 39) {
        this->current_fg = sandpiper::ui::style::default_fg;
      } else if (40 <= values[0] && values[0] <= 47) {
        this->current_fg =
            sandpiper::ui::style::user_base_colour.at(values[0] - 40);
      } else if (100 <= values[0] && values[0] <= 107) {
        this->current_fg =
            sandpiper::ui::style::user_base_colour.at(values[0] - 100);
      } else if (values[0] == 49) {
        this->current_bg = sandpiper::ui::style::default_bg;
      } else {
        support::log.warning
            << "Parser: syntax error. 'M' size:" << values.size()
            << " args:" << values[0] << std::endl;
      }
      break;
    // Style END
    default:
      support::log.debug << "CSI command:" << command
                         << " arg size:" << values.size() << std::endl;
      break;
  }
}
