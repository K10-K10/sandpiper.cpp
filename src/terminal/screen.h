#ifndef SANDPIPER_TERMINAL_SCREEN_H_
#define SANDPIPER_TERMINAL_SCREEN_H_

#include <cstdint>
#include <deque>
#include <utility>
#include <vector>

namespace sandpiper::terminal {

enum class CellFlags : uint16_t {
  NONE = 0,
  WIDE_CHAR = 1 << 0,
  WIDE_CHAR_SPACER = 1 << 1,
  BOLD = 1 << 2,
  FAINT = 1 << 3,
  ITALIC = 1 << 4,
  UNDERLINE = 1 << 5,
  SLOE_BLINK = 1 << 6,
  REVERSE = 1 << 7,
  STRIKETHROUGH = 1 << 8,
  WRAPP = 1 << 9,
};

struct Cell {
  char32_t c = U' ';
  uint32_t bg = 0;  // continue previous #RRGGBB
  uint32_t fg = 0;  // continue previous #RRGGBB
  uint16_t flags = 0;

  bool has_flag(CellFlags flag) const {
    return (flags & static_cast<uint8_t>(flag)) != 0;
  }
  void add_flag(CellFlags flag) { flags |= static_cast<uint8_t>(flag); }
  void remove_flag(CellFlags flag) { flags &= ~static_cast<uint8_t>(flag); }
};

struct Row {
  std::vector<Cell> row;
  bool is_continue = false;
};

class Screen {
 public:
  Screen(uint16_t width, uint16_t height) : width_(width), height_(height) {
    active_grid_.resize(width * height, Cell());
  };
  ~Screen() = default;

  std::vector<Cell>& active_grid() { return this->active_grid_; }
  const std::vector<Cell>& active_grid() const { return this->active_grid_; }
  uint16_t width() const { return this->width_; }
  uint16_t height() const { return this->height_; }
  void resize(uint16_t width, uint16_t height);

  void new_line(bool is_wrap = false);
  std::pair<uint16_t, uint16_t> get_current_cursor_position();
  uint8_t move_cursor(uint16_t x, uint16_t y);
  std::pair<uint16_t, uint16_t> insert(
      uint16_t x, uint16_t y,
      const std::vector<Cell>& cells);  // automatic wrapping

 private:
  bool is_range(uint16_t w, uint16_t h);
  int insert_cell(
      std::vector<Cell>&, uint16_t x, uint16_t y,
      Cell c);  // insert cell EOL. Retrun size(e.g. 1,2) when line break.
  uint32_t calc_index(uint16_t x, uint16_t y);
  bool end_of_line(uint16_t x);

 public:
  void clear();

 private:
  uint16_t width_, height_;
  uint16_t cursor_x_ = 0, cursor_y_ = 0;
  std::vector<Cell> active_grid_;
  std::deque<Row> deactivate_rows_;
  uint16_t max_scrollback_ = 10000;
};
}  // namespace sandpiper::terminal

#endif
