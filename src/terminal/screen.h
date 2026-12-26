// copyright (c) 2026 K10-K10
#ifndef SRC_TERMINAL_SCREEN_H_
#define SRC_TERMINAL_SCREEN_H_

#include <algorithm>
#include <cstdint>
#include <deque>
#include <utility>
#include <vector>

#include "support/logger/logger.h"
#include "ui/style.h"

namespace sandpiper::terminal {

enum class CellFlags : uint16_t {
  NONE = 0,
  WIDE_CHAR = 1 << 0,
  WIDE_CHAR_SPACER = 1 << 1,
  BOLD = 1 << 2,
  FAINT = 1 << 3,
  ITALIC = 1 << 4,
  UNDERLINE = 1 << 5,
  SLOW_BLINK = 1 << 6,
  FAST_BLINK = 1 << 7,
  REVERSE = 1 << 8,
  STRIKETHROUGH = 1 << 9,
  WRAP = 1 << 10,
};
inline uint16_t& operator|=(uint16_t& lhs, CellFlags rhs) {
  lhs |= static_cast<uint16_t>(rhs);
  return lhs;
}

inline uint16_t& operator&=(uint16_t& lhs, CellFlags rhs) {
  lhs &= static_cast<uint16_t>(rhs);
  return lhs;
}

inline constexpr uint16_t operator~(CellFlags flag) {
  return ~static_cast<uint16_t>(flag);
}

struct Cell {
  char32_t c = U' ';
  uint32_t bg = sandpiper::ui::style::default_bg;
  uint32_t fg = sandpiper::ui::style::default_fg;
  uint16_t flags = 0;

  bool has_flag(CellFlags flag) const {
    return (flags & static_cast<uint16_t>(flag)) != 0;
  }
  void add_flag(CellFlags flag) { flags |= static_cast<uint16_t>(flag); }
  void remove_flag(CellFlags flag) { flags &= ~static_cast<uint16_t>(flag); }
};

struct Row {
  std::vector<Cell> row;
  bool is_continue = false;
};

enum class CursorStyle : uint8_t { BLOCK, UNDERLINE, BAR };

class Screen {
 public:
  Screen(uint16_t width, uint16_t height)
      : width_(std::max<uint16_t>(1, width)),
        height_(std::max<uint16_t>(1, height)) {
    active_grid_.resize(static_cast<size_t>(width_) * height_, Cell());
    sandpiper::support::log.debug << "Screen Initalized. Width: " << width
                                  << " height: " << height << std::endl;
  }
  ~Screen() = default;

  std::vector<Cell>& active_grid() { return active_grid_; }
  const std::vector<Cell>& active_grid() const { return active_grid_; }
  const std::deque<Row>& scrollback_rows() const { return scrollback_rows_; }
  const Cell& at(uint16_t x, uint16_t y) const {
    return active_grid_[calc_index(x, y)];
  }
  uint16_t width() const { return width_; }
  uint16_t height() const { return height_; }
  void resize(uint16_t width, uint16_t height);

  std::pair<uint16_t, uint16_t> get_current_cursor_position() const {
    return {cursor_x_, cursor_y_};
  }
  uint16_t cursor_x() const { return cursor_x_; }
  uint16_t cursor_y() const { return cursor_y_; }
  bool cursor_visible() const { return cursor_visible_; }
  void set_cursor_visible(bool visible) { cursor_visible_ = visible; }
  CursorStyle cursor_style() const { return cursor_style_; }
  void set_cursor_style(uint16_t style);

  uint8_t move_cursor(uint16_t x, uint16_t y);
  void move_cursor_rel(int32_t dx, int32_t dy);
  void move_hol();
  void carriage_return() {
    wrap_next_ = false;
    cursor_x_ = 0;
  }
  void backspace();

  void new_line(bool is_wrap = false);
  void put_char(const Cell& cell, uint8_t cell_width = 1);
  std::pair<uint16_t, uint16_t> insert(uint16_t x, uint16_t y,
                                       const std::vector<Cell>& cells);

  void clear();
  void clear_screen(uint8_t mode);
  void clear_line(uint8_t mode);
  void delete_chars(uint16_t count = 1);
  void scroll_up(uint16_t lines = 1);
  void scroll_down(uint16_t lines = 1);

  void dump_debug_json(const std::string& path) const;

  void backup();
  void recover();

 private:
  bool is_range(uint16_t w, uint16_t h) const;
  int insert_cell(std::vector<Cell>& grid, uint16_t x, uint16_t y, Cell c);
  uint32_t calc_index(uint16_t x, uint16_t y) const;
  uint32_t line_start() const;
  bool end_of_line(uint16_t x) const;

 private:
  uint16_t width_, height_;

  bool is_alt_screen = false;
  uint16_t cursor_x_ = 0, cursor_y_ = 0;
  bool cursor_visible_ = true;
  CursorStyle cursor_style_ = CursorStyle::BAR;
  std::vector<Cell> active_grid_;
  std::deque<Row> scrollback_rows_;
  bool wrap_next_ = false;

  uint16_t save_cursor_x_ = 0, save_cursor_y_ = 0;
  bool save_cursor_visible_ = true;
  CursorStyle save_cursor_style_ = CursorStyle::BAR;
  std::vector<Cell> save_active_grid_;
  std::deque<Row> save_scrollback_rows_;

  uint16_t max_scrollback_ = 10000;
};

}  // namespace sandpiper::terminal

#endif  // SRC_TERMINAL_SCREEN_H_
