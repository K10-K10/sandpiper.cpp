#include "terminal/screen.h"

#include <cstdint>
#include <vector>

namespace sandpiper::terminal {
void Screen::resize(uint16_t width, uint16_t height) {
  if (width == 0 || height == 0) {
    return;
  }

  std::vector<Cell> new_grid(width * height, Cell());

  uint16_t copy_width = std::min(this->width_, width);
  uint16_t copy_height = std::min(this->height_, height);

  for (uint16_t y = 0; y < copy_height; ++y) {
    for (uint16_t x = 0; x < copy_width; ++x) {
      new_grid[y * width + x] = this->active_grid_[y * this->width_ + x];
    }
    if (copy_width > 0) {
      uint32_t right_edge = y * width + (copy_width - 1);
      if (new_grid[right_edge].has_flag(CellFlags::WIDE_CHAR)) {
        new_grid[right_edge] = Cell();
      }
    }
  }

  this->active_grid_ = std::move(new_grid);
  this->width_ = width;
  this->height_ = height;

  if (this->cursor_x_ >= width) this->cursor_x_ = width - 1;
  if (this->cursor_y_ >= height) this->cursor_y_ = height - 1;
}

uint8_t Screen::move_cursor(uint16_t x, uint16_t y) {
  if (this->is_range(x, y)) {
    this->cursor_x_ = x;
    this->cursor_y_ = y;
    return 0;
  }
  return 1;
}

void Screen::new_line(bool is_wrap) {
  if (is_wrap) {
    this->cursor_x_ = 0;
  }

  if (this->cursor_y_ + 1 < this->height_) {
    this->cursor_y_++;
    return;
  }

  Row top_row;
  top_row.row.reserve(this->width_);
  for (uint16_t x = 0; x < this->width_; ++x) {
    top_row.row.push_back(this->active_grid_[x]);
  }
  if (this->width_ > 0 &&
      this->active_grid_[this->width_ - 1].has_flag(CellFlags::WRAPP)) {
    top_row.is_continue = true;
  }

  if (this->deactivate_rows_.size() >= this->max_scrollback_ &&
      !this->deactivate_rows_.empty()) {
    this->deactivate_rows_.pop_front();
  }
  this->deactivate_rows_.push_back(std::move(top_row));

  for (uint16_t y = 1; y < this->height_; ++y) {
    for (uint16_t x = 0; x < this->width_; ++x) {
      this->active_grid_[(y - 1) * this->width_ + x] =
          this->active_grid_[y * this->width_ + x];
    }
  }

  uint32_t last_row_start = (this->height_ - 1) * this->width_;
  for (uint16_t x = 0; x < this->width_; ++x) {
    this->active_grid_[last_row_start + x] = Cell();
  }
}

std::pair<uint16_t, uint16_t> Screen::insert(uint16_t x, uint16_t y,
                                             const std::vector<Cell>& cells) {
  if (!is_range(x, y)) {
    return {0, 0};
  }

  uint16_t cx = x;
  uint16_t cy = y;
  for (size_t i = 0; i < cells.size(); ++i) {
    if (cx == this->width_ && cells[i].has_flag(CellFlags::WIDE_CHAR)) {
      this->active_grid_[calc_index(cx, cy)] = Cell();
      this->active_grid_[calc_index(cx, cy)].add_flag(CellFlags::WRAPP);
      cx = 1;
      if (cy + 1 >= this->height_) {
        this->new_line(true);
      } else {
        cy++;
      }
    }
    this->active_grid_[calc_index(cx, cy)] = cells[i];
    if (cx == this->width_) {
      this->active_grid_[calc_index(cx, cy)].add_flag(CellFlags::WRAPP);
      cx = 1;
      if (cy + 1 >= this->height_) {
        this->new_line(true);
      } else {
        cy++;
      }
    } else {
      cx++;
    }
  }
  return {cx, cy};
}

bool Screen::end_of_line(uint16_t x) { return (x == this->width_); }

uint32_t Screen::calc_index(uint16_t x, uint16_t y) {
  return (y - 1) * this->width_ + (x - 1);
};

void Screen::clear() {
  this->active_grid_.assign(this->width_ * this->height_, Cell());
  this->cursor_x_ = 0;
  this->cursor_y_ = 0;
  this->deactivate_rows_.clear();
}

bool Screen::is_range(uint16_t w, uint16_t h) {
  bool good_w = 0 < w && w <= this->width_;
  bool good_h = 0 < h && h <= this->height_;
  return good_w & good_h;
}

}  // namespace sandpiper::terminal
