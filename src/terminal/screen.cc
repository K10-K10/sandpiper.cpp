// copyright (c) 2026 K10-K10
#include "terminal/screen.h"

#include <algorithm>
#include <utility>
#include <vector>

#include "support/logger/logger.h"

namespace sandpiper::terminal {

bool Screen::is_range(uint16_t w, uint16_t h) const {
  return w < width_ && h < height_;
}

uint32_t Screen::calc_index(uint16_t x, uint16_t y) const {
  return static_cast<uint32_t>(y) * width_ + x;
}

bool Screen::end_of_line(uint16_t x) const { return x >= width_; }

uint8_t Screen::move_cursor(uint16_t x, uint16_t y) {
  cursor_x_ = std::min<uint16_t>(x, width_ > 0 ? width_ - 1 : 0);
  cursor_y_ = std::min<uint16_t>(y, height_ > 0 ? height_ - 1 : 0);
  return 0;
}

void Screen::move_cursor_rel(int16_t dx, int16_t dy) {
  int32_t nx = static_cast<int32_t>(cursor_x_) + dx;
  int32_t ny = static_cast<int32_t>(cursor_y_) + dy;
  cursor_x_ = static_cast<uint16_t>(
      std::clamp<int32_t>(nx, 0, static_cast<int32_t>(width_) - 1));
  cursor_y_ = static_cast<uint16_t>(
      std::clamp<int32_t>(ny, 0, static_cast<int32_t>(height_) - 1));
}

void Screen::move_hol() { cursor_x_ = 0; }

uint32_t Screen::line_start() const {
  uint16_t cur_cursor_y = this->cursor_y_;
  while (cur_cursor_y > 0) {
    uint32_t row_start = calc_index(0, cur_cursor_y);
    if (this->active_grid_[row_start].has_flag(
            sandpiper::terminal::CellFlags::WRAP)) {
      cur_cursor_y -= 1;
    } else {
      break;
    }
  }

  return calc_index(0, cur_cursor_y);
}

void Screen::backspace() {
  if (cursor_x_ > 0) {
    --cursor_x_;
  }
}

void Screen::scroll_up(uint16_t lines) {
  if (lines == 0 || height_ == 0) return;

  const uint16_t rows_to_scroll = std::min(lines, height_);
  for (uint16_t l = 0; l < rows_to_scroll; ++l) {
    Row top_row;
    const auto row_start =
        active_grid_.begin() + static_cast<size_t>(l) * width_;
    top_row.row.assign(row_start, row_start + width_);
    scrollback_rows_.push_back(std::move(top_row));
    if (scrollback_rows_.size() > max_scrollback_) {
      scrollback_rows_.pop_front();
    }
  }

  const size_t cells_to_scroll = static_cast<size_t>(rows_to_scroll) * width_;
  std::move(active_grid_.begin() + cells_to_scroll, active_grid_.end(),
            active_grid_.begin());
  std::fill(active_grid_.end() - cells_to_scroll, active_grid_.end(), Cell());
}

void Screen::scroll_down(uint16_t lines) {
  if (lines == 0 || height_ == 0) return;

  const uint16_t rows_to_scroll = std::min(lines, height_);
  const size_t cells_to_scroll = static_cast<size_t>(rows_to_scroll) * width_;
  std::move_backward(active_grid_.begin(), active_grid_.end() - cells_to_scroll,
                     active_grid_.end());
  std::fill(active_grid_.begin(), active_grid_.begin() + cells_to_scroll,
            Cell());
}

void Screen::new_line(bool is_wrap) {
  (void)is_wrap;
  if (cursor_y_ + 1 < height_) {
    ++cursor_y_;
  } else {
    scroll_up(1);
  }
}

int Screen::insert_cell(std::vector<Cell>& grid, uint16_t x, uint16_t y,
                        Cell c) {
  if (!is_range(x, y)) return 0;
  grid[calc_index(x, y)] = c;
  return 1;
}

void Screen::put_char(const Cell& cell) {
  bool is_wide = cell.has_flag(CellFlags::WIDE_CHAR);
  uint16_t char_width = is_wide ? 2 : 1;

  if (cursor_x_ + char_width > width_) {
    cursor_x_ = 0;
    new_line(true);
  }

  insert_cell(active_grid_, cursor_x_, cursor_y_, cell);
  ++cursor_x_;

  if (is_wide && cursor_x_ < width_) {
    Cell spacer = cell;
    spacer.c = U' ';
    spacer.remove_flag(CellFlags::WIDE_CHAR);
    spacer.add_flag(CellFlags::WIDE_CHAR_SPACER);
    insert_cell(active_grid_, cursor_x_, cursor_y_, spacer);
    ++cursor_x_;
  }
}

std::pair<uint16_t, uint16_t> Screen::insert(uint16_t x, uint16_t y,
                                             const std::vector<Cell>& cells) {
  move_cursor(x, y);
  for (const auto& c : cells) {
    put_char(c);
  }
  return {cursor_x_, cursor_y_};
}

void Screen::clear() {
  std::fill(active_grid_.begin(), active_grid_.end(), Cell());
  cursor_x_ = 0;
  cursor_y_ = 0;
}

void Screen::clear_screen(uint8_t mode) {
  uint32_t cur = calc_index(cursor_x_, cursor_y_);
  if (mode == 0) {
    std::fill(active_grid_.begin() + cur, active_grid_.end(), Cell());
  } else if (mode == 1) {
    std::fill(active_grid_.begin(), active_grid_.begin() + cur + 1, Cell());
  } else if (mode == 2 || mode == 3) {
    std::fill(active_grid_.begin(), active_grid_.end(), Cell());
  }
}

void Screen::clear_line(uint8_t mode) {
  uint32_t row_start = calc_index(0, cursor_y_);
  uint32_t row_end = row_start + width_;
  uint32_t cur = calc_index(cursor_x_, cursor_y_);

  if (mode == 0) {
    std::fill(active_grid_.begin() + cur, active_grid_.begin() + row_end,
              Cell());
  } else if (mode == 1) {
    std::fill(active_grid_.begin() + row_start, active_grid_.begin() + cur + 1,
              Cell());
  } else if (mode == 2) {
    std::fill(active_grid_.begin() + row_start, active_grid_.begin() + row_end,
              Cell());
  }
}

void Screen::resize(uint16_t width, uint16_t height) {
  uint16_t new_w = std::max<uint16_t>(1, width);
  uint16_t new_h = std::max<uint16_t>(1, height);

  std::vector<Cell> new_grid(static_cast<size_t>(new_w) * new_h, Cell());
  uint16_t copy_w = std::min(width_, new_w);
  uint16_t copy_h = std::min(height_, new_h);

  for (uint16_t y = 0; y < copy_h; ++y) {
    for (uint16_t x = 0; x < copy_w; ++x) {
      new_grid[static_cast<size_t>(y) * new_w + x] =
          active_grid_[calc_index(x, y)];
    }
  }

  width_ = new_w;
  height_ = new_h;
  active_grid_ = std::move(new_grid);
  move_cursor(cursor_x_, cursor_y_);
}

}  // namespace sandpiper::terminal
