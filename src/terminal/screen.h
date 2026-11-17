#ifndef SANDPIPER_TERMINAL_SCREEN_H_
#define SANDPIPER_TERMINAL_SCREEN_H_

#include <cstdint>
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
};

struct Cell {
  char32_t c = U' ';
  uint32_t bg = 0;  // continue previous
  uint32_t fg = 0;  // continue previous
  CellFlags flags : 8 = CellFlags::NONE;
};

class Screen {
 public:
  Screen(uint16_t width, uint16_t height) : width_(width), height_(height) {
    grid_.resize(width * height, Cell());
  };
  ~Screen() = default;

  void resize(uint16_t width, uint16_t height);

  uint8_t move_cursor(uint16_t x, uint16_t y);
  uint8_t insert(uint16_t x, uint16_t y, const std::vector<Cell>& cells);

 private:
  bool is_range(uint16_t w, uint16_t h);
  int insert_cell(
      std::vector<Cell>&, uint16_t x, uint16_t y,
      Cell c);  // insert cell EOL. Retrun size(e.g. 1,2) when line break.

 public:
  void clear();

 private:
  uint16_t width_, height_;
  uint16_t cursor_x = 0, cursor_y = 0;
  std::vector<Cell> grid_;
};
}  // namespace sandpiper::terminal

#endif
