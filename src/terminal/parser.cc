// copyright (c) 2026 K10-K10

#include "terminal/parser.h"

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

#include "pty/pty_session.h"
#include "support/logger/logger.h"
#include "terminal/screen.h"
#include "ui/style.h"
#include "ui/window.h"

namespace sandpiper::terminal::parser_regex {}

namespace {

bool is_wide_codepoint(char32_t codepoint) {
  return (codepoint >= 0x1100 && codepoint <= 0x115F) || codepoint == 0x2329 ||
         codepoint == 0x232A ||
         (codepoint >= 0x2E80 && codepoint <= 0xA4CF && codepoint != 0x303F) ||
         (codepoint >= 0xAC00 && codepoint <= 0xD7A3) ||
         (codepoint >= 0xF900 && codepoint <= 0xFAFF) ||
         (codepoint >= 0xFE10 && codepoint <= 0xFE19) ||
         (codepoint >= 0xFE30 && codepoint <= 0xFE6F) ||
         (codepoint >= 0xFF00 && codepoint <= 0xFF60) ||
         (codepoint >= 0xFFE0 && codepoint <= 0xFFE6) ||
         (codepoint >= 0x1F300 && codepoint <= 0x1FAFF) ||
         (codepoint >= 0x20000 && codepoint <= 0x3FFFD);
}

}  // namespace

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
  const auto parse_start = std::chrono::steady_clock::now();
  sandpiper::support::log.debug << "Feeded string: " << escape_raw_bytes(ptr)
                                << std::endl;
  for (unsigned char ch : ptr) {
    if (this->utf8_remaining_ > 0 &&
        this->current_state_ == sandpiper::terminal::parser::State::NORMAL) {
      if ((ch & 0xC0) == 0x80) {
        this->utf8_codepoint_ = (this->utf8_codepoint_ << 6) | (ch & 0x3F);
        --this->utf8_remaining_;
        if (this->utf8_remaining_ == 0) {
          sandpiper::terminal::Cell c{this->utf8_codepoint_, this->current_bg,
                                      this->current_fg, this->current_flag};
          screen_.put_char(c, is_wide_codepoint(this->utf8_codepoint_) ? 2 : 1);
          this->utf8_codepoint_ = 0;
        }
        continue;
      }

      sandpiper::terminal::Cell c{U'\xFFFD', this->current_bg, this->current_fg,
                                  this->current_flag};
      screen_.put_char(c);
      this->utf8_remaining_ = 0;
      this->utf8_codepoint_ = 0;
      if ((ch & 0xC0) == 0x80) {
        continue;
      }
    }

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
          if ((ch & 0x80) == 0) {
            sandpiper::terminal::Cell c{ch, this->current_bg, this->current_fg,
                                        this->current_flag};
            screen_.put_char(c);
          } else if ((ch & 0xE0) == 0xC0) {
            this->utf8_codepoint_ = ch & 0x1F;
            this->utf8_remaining_ = 1;
          } else if ((ch & 0xF0) == 0xE0) {
            this->utf8_codepoint_ = ch & 0x0F;
            this->utf8_remaining_ = 2;
          } else if ((ch & 0xF8) == 0xF0) {
            this->utf8_codepoint_ = ch & 0x07;
            this->utf8_remaining_ = 3;
          } else {
            sandpiper::terminal::Cell c{U'\xFFFD', this->current_bg,
                                        this->current_fg, this->current_flag};
            screen_.put_char(c);
          }
        }
        break;
      case sandpiper::terminal::parser::State::ESC:
        if (ch == '[') {
          current_state_ = sandpiper::terminal::parser::State::CSI;
          current_value_ = 0;
          has_current_value_ = false;
          is_private_ = false;
          csi_intermediate_ = '\0';
          values_.clear();
        } else if (ch == ']') {
          current_state_ = sandpiper::terminal::parser::State::OSC;
          osc_option_.clear();
          osc_payload_.clear();
          osc_escaped_ = false;
          osc_in_payload_ = false;
        } else if (ch == '7') {
          save_cursor_position();
          current_state_ = sandpiper::terminal::parser::State::NORMAL;
        } else if (ch == '8') {
          restore_cursor_position();
          current_state_ = sandpiper::terminal::parser::State::NORMAL;
        } else if (ch == 'c') {
          screen_.set_cursor_style(0);
          current_state_ = sandpiper::terminal::parser::State::NORMAL;
        } else if (ch == '(' || ch == ')' || ch == '*' || ch == '+') {
          current_state_ = sandpiper::terminal::parser::State::ESC_CHARSET;
        } else {
          current_state_ = sandpiper::terminal::parser::State::NORMAL;
        }
        break;

      case sandpiper::terminal::parser::State::ESC_CHARSET:
        current_state_ = sandpiper::terminal::parser::State::NORMAL;
        break;
      case sandpiper::terminal::parser::State::CSI:
        if (ch == '\x1b') {
          current_state_ = sandpiper::terminal::parser::State::ESC;
          current_value_ = 0;
          values_.clear();
          this->is_private_ = false;
          csi_intermediate_ = '\0';
        } else if (ch >= '0' && ch <= '9') {
          const std::uint16_t digit = ch - '0';
          if (current_value_ <= (UINT16_MAX - digit) / 10) {
            current_value_ = current_value_ * 10 + digit;
          } else {
            current_value_ = UINT16_MAX;
          }
        } else if (ch == ';' || ch == ':') {
          values_.push_back(current_value_);
          current_value_ = 0;
        } else if (ch == '?') {
          this->is_private_ = true;
        } else if (ch >= 0x20 && ch <= 0x2F) {
          csi_intermediate_ = ch;
        } else if (ch >= 0x40 && ch <= 0x7E) {
          values_.push_back(current_value_);
          this->handle_CSI(ch, values_);
          current_state_ = sandpiper::terminal::parser::State::NORMAL;
          current_value_ = 0;
          values_.clear();
          this->is_private_ = false;
          csi_intermediate_ = '\0';
        }
        break;
      case sandpiper::terminal::parser::State::OSC: {
        auto finish_osc = [&]() {
          this->handle_OSC(osc_option_, osc_payload_);
          osc_option_.clear();
          osc_payload_.clear();
          osc_in_payload_ = false;
          osc_escaped_ = false;
          current_state_ = sandpiper::terminal::parser::State::NORMAL;
        };

        if (ch == '\x07' || ch == '\x9c') {
          finish_osc();
        } else if (ch == '\x1b') {
          osc_escaped_ = true;
        } else if (osc_escaped_) {
          if (ch == '\\') {
            finish_osc();
          } else {
            osc_escaped_ = false;
            auto& target = osc_in_payload_ ? osc_payload_ : osc_option_;
            target.push_back('\x1b');
            target.push_back(static_cast<char>(ch));
          }
        } else if (!osc_in_payload_) {
          if (ch == ';') {
            osc_in_payload_ = true;
          } else {
            osc_option_.push_back(static_cast<char>(ch));
          }
        } else {
          osc_payload_.push_back(static_cast<char>(ch));
        }
        break;
      }
      default:
        sandpiper::support::log.warning << "Unsupported EscapeCode."
                                        << std::endl;
        break;
    }
  }
  const auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
      std::chrono::steady_clock::now() - parse_start);
  sandpiper::support::log.debug << "Parser::feed bytes=" << ptr.size()
                                << " elapsed_us=" << elapsed.count()
                                << std::endl;
  this->elapsed_cnt_ += elapsed.count();
  ++feed_cnt_;
  if (elapsed.count() > this->max_elapsed_) {
    max_elapsed_ = elapsed.count();
  }
}

void sandpiper::terminal::Parser::save_cursor_position() {
  saved_cursor_x_ = screen_.cursor_x();
  saved_cursor_y_ = screen_.cursor_y();
  has_saved_cursor_ = true;
}

void sandpiper::terminal::Parser::restore_cursor_position() {
  if (has_saved_cursor_) {
    screen_.move_cursor(saved_cursor_x_, saved_cursor_y_);
  }
}

void sandpiper::terminal::Parser::handle_CSI(
    unsigned char command, const std::vector<std::uint16_t>& values) {
  auto get_param = [&](size_t index, uint16_t default_val = 1) -> uint16_t {
    if (index >= values.size() || values[index] == 0) {
      return default_val;
    }
    return values[index];
  };

  switch (command) {
    // Cursor moving BEGIN
    case 'A': {  // CUU: Cursor Up
      int32_t n = get_param(0, 1);
      this->screen_.move_cursor_rel(0, -n);
      break;
    }
    case 'B': {  // CUD: Cursor Down
      int32_t n = get_param(0, 1);
      this->screen_.move_cursor_rel(0, n);
      break;
    }
    case 'C': {  // CUF: Cursor Forward
      int32_t n = get_param(0, 1);
      this->screen_.move_cursor_rel(n, 0);
      break;
    }
    case 'D': {  // CUB: Cursor Backward
      int32_t n = get_param(0, 1);
      this->screen_.move_cursor_rel(-n, 0);
      break;
    }
    case 'E': {  // CNL: Cursor Next Line
      int32_t n = get_param(0, 1);
      this->screen_.move_cursor_rel(0, n);
      this->screen_.move_hol();
      break;
    }
    case 'F': {  // CPL: Cursor Previous Line
      int32_t n = get_param(0, 1);
      this->screen_.move_cursor_rel(0, -n);
      this->screen_.move_hol();
      break;
    }
    case 'G': {  // CHA: Cursor Horizontal Absolute (1-indexed -> 0-indexed)
      const uint16_t param = get_param(0, 1);
      uint16_t col = param > 0 ? param - 1 : 0;
      this->screen_.move_cursor(col, this->screen_.cursor_y());
      break;
    }
    case 'd': {  // VPA: Cursor Vertical Absolute
      const uint16_t param = get_param(0, 1);
      const uint16_t row = param > 0 ? param - 1 : 0;
      this->screen_.move_cursor(this->screen_.cursor_x(), row);
      break;
    }
    case 'H':
    case 'f': {  // CUP: Cursor Position (1-indexed -> 0-indexed)
      uint16_t r = get_param(0, 1);
      uint16_t c = get_param(1, 1);
      uint16_t row = (r > 0) ? r - 1 : 0;
      uint16_t col = (c > 0) ? c - 1 : 0;
      this->screen_.move_cursor(col, row);
      break;
    }
    // Cursor moving END

    // Scrolling BEGIN
    case 'S':
      this->screen_.scroll_up(get_param(0, 1));
      break;
    case 'T':
      this->screen_.scroll_down(get_param(0, 1));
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
      } else if (values[0] == 3) {
        this->screen_.clear_screen(3);
      } else {
        support::log.warning << "Parser: syntax error. 'J' args:" << values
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
        support::log.warning << "Parser: syntax error. 'K' args:" << values
                             << std::endl;
      }
      break;

    case 'P':
      this->screen_.delete_chars(get_param(0, 1));
      break;
    // Erase END

    // Style BEGIN
    case 'm': {
      std::size_t index = 0;
      while (index < values.size()) {
        if (values[index] == 0) {
          this->current_bg = sandpiper::ui::style::default_bg;
          this->current_fg = sandpiper::ui::style::default_fg;
          this->current_flag = 0;
        } else if (values[index] == 1) {
          this->current_flag |= sandpiper::terminal::CellFlags::BOLD;
        } else if (values[index] == 2) {
          this->current_flag |= sandpiper::terminal::CellFlags::FAINT;
        } else if (values[index] == 3) {
          this->current_flag |= sandpiper::terminal::CellFlags::ITALIC;
        } else if (values[index] == 4) {
          this->current_flag |= sandpiper::terminal::CellFlags::UNDERLINE;
        } else if (values[index] == 5) {
          this->current_flag |= sandpiper::terminal::CellFlags::SLOW_BLINK;
        } else if (values[index] == 6) {
          this->current_flag |= sandpiper::terminal::CellFlags::FAST_BLINK;
        } else if (values[index] == 7) {
          this->current_flag |= sandpiper::terminal::CellFlags::REVERSE;
        } else if (values[index] == 9) {
          this->current_flag |= sandpiper::terminal::CellFlags::STRIKETHROUGH;
        } else if (values[index] == 21) {
          this->current_flag &= ~sandpiper::terminal::CellFlags::BOLD;
        } else if (values[index] == 22) {
          this->current_flag &= ~sandpiper::terminal::CellFlags::FAINT;
          this->current_flag &= ~sandpiper::terminal::CellFlags::BOLD;
        } else if (values[index] == 23) {
          this->current_flag &= ~sandpiper::terminal::CellFlags::ITALIC;
        } else if (values[index] == 24) {
          this->current_flag &= ~sandpiper::terminal::CellFlags::UNDERLINE;
        } else if (values[index] == 25) {
          this->current_flag &= ~sandpiper::terminal::CellFlags::SLOW_BLINK;
        } else if (values[index] == 26) {
          this->current_flag &= ~sandpiper::terminal::CellFlags::FAST_BLINK;
        } else if (values[index] == 27) {
          this->current_flag &= ~sandpiper::terminal::CellFlags::REVERSE;
        } else if (values[index] == 28) {
          // 28: no conceal flag is currently represented.
        } else if (values[index] == 29) {
          this->current_flag &= ~sandpiper::terminal::CellFlags::STRIKETHROUGH;
        } else if (30 <= values[index] && values[index] <= 37) {
          this->current_fg =
              sandpiper::ui::style::user_base_colour.at(values[index] - 30);
        } else if (values[index] == 38) {
          if (values[1] == 2) {
            // 24bit
            this->current_fg = values[2] << 16;
            this->current_fg += values[3] << 8;
            this->current_fg += values[4];
            break;
          } else if (values[1] == 5) {
            // 256 colour palette
            std::uint8_t idx = values[2];
            if (idx < 16) {
              this->current_fg = sandpiper::ui::style::sys16[idx];
            } else if (idx < 232) {
              constexpr auto to_rgb = [](std::uint8_t v) -> std::uint32_t {
                return (v == 0) ? 0 : (55 + 40 * v);
              };
              std::uint8_t c = idx - 16;
              std::uint32_t r = to_rgb(c / 36);
              std::uint32_t g = to_rgb((c / 6) % 6);
              std::uint32_t b = to_rgb(c % 6);
              this->current_fg = (r << 16) | (g << 8) | b;
            } else {
              std::uint32_t v = 8 + 10 * (idx - 232);
              this->current_fg = (v << 16) | (v << 8) | v;
            }
            break;
          } else {
            break;
          }
        } else if (90 <= values[index] && values[index] <= 97) {
          this->current_fg =
              sandpiper::ui::style::user_base_colour.at(values[index] - 90);
        } else if (values[index] == 39) {
          this->current_fg = sandpiper::ui::style::default_fg;
        } else if (40 <= values[index] && values[index] <= 47) {
          this->current_bg =
              sandpiper::ui::style::user_base_colour.at(values[index] - 40);
        } else if (values[index] == 48) {
          if (values[1] == 2) {
            // 24bit
            this->current_bg = values[2] << 16;
            this->current_bg += values[3] << 8;
            this->current_bg += values[4];
            break;
          } else if (values[1] == 5) {
            // 256 colour palette
            std::uint8_t idx = values[2];
            if (idx < 16) {
              this->current_bg = sandpiper::ui::style::sys16[idx];
            } else if (idx < 232) {
              constexpr auto to_rgb = [](std::uint8_t v) -> std::uint32_t {
                return (v == 0) ? 0 : (55 + 40 * v);
              };
              std::uint8_t c = idx - 16;
              std::uint32_t r = to_rgb(c / 36);
              std::uint32_t g = to_rgb((c / 6) % 6);
              std::uint32_t b = to_rgb(c % 6);
              this->current_bg = (r << 16) | (g << 8) | b;
            } else {
              std::uint32_t v = 8 + 10 * (idx - 232);
              this->current_bg = (v << 16) | (v << 8) | v;
            }
            break;
          } else {
            break;
          }
        } else if (100 <= values[index] && values[index] <= 107) {
          this->current_bg =
              sandpiper::ui::style::user_base_colour.at(values[index] - 100);
        } else if (values[index] == 49) {
          this->current_bg = sandpiper::ui::style::default_bg;
        } else {
          support::log.warning
              << "Parser: syntax error. 'm' size:" << values.size()
              << " args:" << values << std::endl;
        }
        ++index;
      }
      break;
    }
      // Style END

      // Call-back BEGIN

    case 'h': {
      if (this->is_private_) {
        if (values.empty()) {
          sandpiper::support::log.warning
              << "Parser: 'h' private values is empty." << std::endl;
          break;
        }
        for (const auto mode : values) {
          if (mode == 1049) {
            sandpiper::support::log.debug << "Enter Alternative screen."
                                          << std::endl;
            this->screen_.backup();
            this->screen_.clear_screen(2);
            this->screen_.move_cursor(0, 0);
          } else if (mode == 1047 || mode == 47) {
            this->screen_.backup();
          } else if (mode == 25) {
            this->screen_.set_cursor_visible(true);
          }
        }
      }
      break;
    }
    case 'l': {
      if (this->is_private_) {
        if (values.empty()) {
          sandpiper::support::log.warning
              << "Parser: 'l' private values is empty." << std::endl;
          break;
        }
        for (const auto mode : values) {
          if (mode == 1049 || mode == 1047 || mode == 47) {
            sandpiper::support::log.debug << "Exit Alternative screen."
                                          << std::endl;
            this->screen_.recover();
          } else if (mode == 25) {
            this->screen_.set_cursor_visible(false);
          }
        }
      }
      break;
    }

    case 'p': {
      if (csi_intermediate_ != '$') break;

      for (const uint16_t mode : values) {
        uint16_t status = 0;
        if (is_private_ && (mode == 1000 || mode == 1006)) {
          status = 2;
        } else if (is_private_ && mode == 25) {
          status = screen_.cursor_visible() ? 1 : 2;
        }

        std::string response = "\x1b[";
        if (is_private_) response += '?';
        response += std::to_string(mode) + ";" + std::to_string(status) + "$y";
        parent_.write_input(response);
      }
      break;
    }
    case 'q': {
      if (!is_private_ && csi_intermediate_ == ' ') {
        const uint16_t style = values.empty() ? 0 : values[0];
        screen_.set_cursor_style(style);
      }
      break;
    }
    case 's': {
      if (!is_private_ && csi_intermediate_ == '\0' &&
          (values.empty() || values[0] == 0)) {
        save_cursor_position();
      }
      break;
    }
    case 'u': {
      if (is_private_ && csi_intermediate_ == '\0') {
        parent_.write_input("\x1b[?0u");
      } else if (!is_private_ && csi_intermediate_ == '\0') {
        restore_cursor_position();
      }
      break;
    }

    case 't': {
      if (values.empty()) break;
      if (values[0] == 18) {
        std::string res = "\x1b[8;" + std::to_string(this->screen_.height()) +
                          ";" + std::to_string(this->screen_.width()) + "t";
        this->parent_.write_input(res);
      }
      if (values[0] == 14) {
        uint32_t height_px = this->screen_.height() * 16;
        uint32_t width_px = this->screen_.width() * 8;
        std::string res = "\x1b[4;" + std::to_string(height_px) + ";" +
                          std::to_string(width_px) + "t";
        this->parent_.write_input(res.data(), res.size());
      }
      break;
    }
    case 'c': {
      if (this->is_private_) break;
      if (false) {
        std::string res = "\x1b[>0;115;0c";
        this->parent_.write_input(res.data(), res.size());
      } else {
        std::string res = "\x1b[?62;c";
        this->parent_.write_input(res.data(), res.size());
      }
      break;
    }
    case 'n': {
      if (!this->is_private_ && !values.empty()) {
        if (values[0] == 6) {
          std::string res = "\x1b[" +
                            std::to_string(this->screen_.cursor_y() + 1) + ";" +
                            std::to_string(this->screen_.cursor_x() + 1) + "R";
          this->parent_.write_input(res.data(), res.size());
        } else if (values[0] == 5) {
          std::string res = "\x1b[0n";
          this->parent_.write_input(res.data(), res.size());
        }
      }
      break;
    }
      // Call-back END

    default:
      support::log.warning << "Unsupported CSI command:" << command
                           << " args:" << values << std::endl;
      break;
  }
}

static std::string parse_osc7_cwd(const std::string& payload) {
  constexpr std::string_view prefix = "file://";
  if (payload.rfind(prefix, 0) != 0) return {};

  const size_t path_pos = payload.find('/', prefix.size());
  if (path_pos == std::string::npos) return {};

  const std::string_view encoded_path(payload.data() + path_pos,
                                      payload.size() - path_pos);

  std::string path;
  path.reserve(encoded_path.size());
  for (size_t i = 0; i < encoded_path.size(); ++i) {
    if (encoded_path[i] == '%' && i + 2 < encoded_path.size() &&
        std::isxdigit(static_cast<unsigned char>(encoded_path[i + 1])) &&
        std::isxdigit(static_cast<unsigned char>(encoded_path[i + 2]))) {
      auto hex = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        return c - 'A' + 10;
      };
      path.push_back(static_cast<char>((hex(encoded_path[i + 1]) << 4) |
                                       hex(encoded_path[i + 2])));
      i += 2;
    } else {
      path.push_back(encoded_path[i]);
    }
  }
  return path;
}

static std::string format_osc_color_response(std::uint32_t color) {
  constexpr char hex[] = "0123456789abcdef";
  std::string response = "\x1b]11;rgb:";
  for (int shift = 16; shift >= 0; shift -= 8) {
    const std::uint16_t component =
        static_cast<std::uint16_t>((color >> shift) & 0xff) * 0x101;
    response += hex[(component >> 12) & 0xf];
    response += hex[(component >> 8) & 0xf];
    response += hex[(component >> 4) & 0xf];
    response += hex[component & 0xf];
    if (shift != 0) response += '/';
  }
  response += "\x1b\\";
  return response;
}

void sandpiper::terminal::Parser::handle_OSC(const std::string& opt,
                                             const std::string& value) {
  support::log.debug << "OSC handle op: " << opt << "val : " << value
                     << std::endl;
  if (opt == "0") {
    sandpiper::ui::window.change_window_title(value);
    sandpiper::ui::window.change_icon_name(value);
  } else if (opt == "1") {
    sandpiper::ui::window.change_icon_name(value);
  } else if (opt == "2") {
    sandpiper::ui::window.change_window_title(value);
  } else if (opt == "7") {
    sandpiper::ui::window.change_current_dir(parse_osc7_cwd(value));
  } else if (opt == "11" && value == "?") {
    parent_.write_input(
        format_osc_color_response(sandpiper::ui::style::default_bg));
  } else {
    support::log.warning << "Unsupported OSC command:" << opt
                         << " val: " << value << std::endl;
  }
}
