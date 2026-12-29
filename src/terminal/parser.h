// cppright (c) 2026 K10-K10

// NOTE: depending
// https://invisible-island.net/xterm/ctlseqs/ctlseqs.html

#ifndef SRC_TERMINAL_PARSER_H_
#define SRC_TERMINAL_PARSER_H_

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "terminal/screen.h"
#include "ui/style.h"

namespace sandpiper::pty {
class pty;
}
namespace sandpiper::terminal {
namespace parser {
enum class State {
  NORMAL,
  ESC,
  CSI,
  OSC,
  APC,
  ESC_CHARSET,
};
}

class Parser {
 public:
  explicit Parser(sandpiper::terminal::Screen& screen,
                  sandpiper::pty::pty& parent)
      : screen_(screen), parent_(parent) {}
  void feed(const std::string_view& ptr);

 private:
  void handle_CSI(unsigned char command,
                  const std::vector<std::uint16_t>& values);
  void handle_OSC(const std::string& command, const std::string& value);
  void save_cursor_position();
  void restore_cursor_position();

 public:
  std::uint64_t get_avg() const {
    if (feed_cnt_ == 0) {
      return 0;
    }
    return (elapsed_cnt_ + (feed_cnt_ / 2)) / feed_cnt_;
  }
  std::uint64_t get_max_elapsed() const { return max_elapsed_; }
  std::uint64_t get_feed_count() const { return feed_cnt_; }

 private:
  parser::State current_state_ = parser::State::NORMAL;
  std::uint16_t current_value_ = 0;
  bool has_current_value_ = false;
  bool is_private_ = false;
  unsigned char csi_intermediate_ = '\0';
  std::vector<std::uint16_t> values_;
  std::string osc_option_;
  std::string osc_payload_;
  bool osc_escaped_ = false;
  bool osc_in_payload_ = false;
  std::uint32_t utf8_codepoint_ = 0;
  unsigned int utf8_remaining_ = 0;
  uint32_t current_bg =
      sandpiper::ui::style::default_bg;  // continue previous #RRGGBB
  uint32_t current_fg =
      sandpiper::ui::style::default_fg;  // continue previous #RRGGBB
  uint16_t current_flag = 0;
  uint16_t saved_cursor_x_ = 0;
  uint16_t saved_cursor_y_ = 0;
  bool has_saved_cursor_ = false;
  std::uint64_t elapsed_cnt_ = 0;
  std::uint64_t max_elapsed_ = 0;
  std::uint64_t feed_cnt_ = 0;
  sandpiper::terminal::Screen& screen_;
  sandpiper::pty::pty& parent_;
};

}  // namespace sandpiper::terminal

#endif  // SRC_TERMINAL_PARSER_H_
