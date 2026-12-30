// copyright (c) 2026 K10-K10
#include "terminal/screen.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <utility>
#include <vector>

#include "support/logger/logger.h"

namespace sandpiper::terminal {

bool Screen::is_range(uint16_t w, uint16_t h) const {
  return w < width_ && h < height_;
}

uint32_t Screen::calc_index(uint16_t x, uint16_t y) const {
  return (static_cast<uint32_t>(y) * width_) + x;
}

bool Screen::end_of_line(uint16_t x) const { return x >= width_; }

uint8_t Screen::move_cursor(uint16_t x, uint16_t y) {
  wrap_next_ = false;
  cursor_x_ = std::min<uint16_t>(x, width_ > 0 ? width_ - 1 : 0);
  cursor_y_ = std::min<uint16_t>(y, height_ > 0 ? height_ - 1 : 0);
  return 0;
}

void Screen::set_cursor_style(uint16_t style) {
  if (style == 0 || (style >= 5 && style <= 6)) {
    cursor_style_ = CursorStyle::BAR;
  } else if (style <= 2) {
    cursor_style_ = CursorStyle::BLOCK;
  } else if (style <= 4) {
    cursor_style_ = CursorStyle::UNDERLINE;
  }
}

void Screen::move_cursor_rel(int32_t dx, int32_t dy) {
  wrap_next_ = false;
  int32_t nx = static_cast<int32_t>(cursor_x_) + dx;
  int32_t ny = static_cast<int32_t>(cursor_y_) + dy;
  cursor_x_ = static_cast<uint16_t>(
      std::clamp<int32_t>(nx, 0, static_cast<int32_t>(width_) - 1));
  cursor_y_ = static_cast<uint16_t>(
      std::clamp<int32_t>(ny, 0, static_cast<int32_t>(height_) - 1));
}

void Screen::move_hol() {
  wrap_next_ = false;
  cursor_x_ = 0;
}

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
  wrap_next_ = false;
  if (cursor_x_ > 0) {
    --cursor_x_;
  }
}

void Screen::scroll_up(uint16_t lines) {
  if (lines == 0 || height_ == 0) { return;
}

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
  if (lines == 0 || height_ == 0) { return;
}

  const uint16_t rows_to_scroll = std::min(lines, height_);
  const size_t cells_to_scroll = static_cast<size_t>(rows_to_scroll) * width_;
  std::move_backward(active_grid_.begin(), active_grid_.end() - cells_to_scroll,
                     active_grid_.end());
  std::fill(active_grid_.begin(), active_grid_.begin() + cells_to_scroll,
            Cell());
}

void Screen::new_line(bool is_wrap) {
  if (!is_wrap) { wrap_next_ = false;
}
  if (cursor_y_ + 1 < height_) {
    ++cursor_y_;
  } else {
    scroll_up(1);
  }
}

int Screen::insert_cell(std::vector<Cell>& grid, uint16_t x, uint16_t y,
                        Cell c) {
  if (!is_range(x, y)) { return 0;
}
  grid[calc_index(x, y)] = c;
  return 1;
}

void Screen::put_char(const Cell& cell, uint8_t cell_width) {
  const uint16_t span =
      std::min<uint16_t>(std::max<uint16_t>(cell_width, 1), width_);
  if (wrap_next_ || cursor_x_ + span > width_) {
    wrap_next_ = false;
    cursor_x_ = 0;
    cursor_y_++;
    if (cursor_y_ >= height_) {
      scroll_up(1);
      cursor_y_ = height_ - 1;
    }
    active_grid_[calc_index(0, cursor_y_)].add_flag(CellFlags::WRAP);
  }

  Cell leading_cell = cell;
  if (span > 1) { leading_cell.add_flag(CellFlags::WIDE_CHAR);
}
  active_grid_[calc_index(cursor_x_, cursor_y_)] = leading_cell;

  for (uint16_t offset = 1; offset < span; ++offset) {
    Cell spacer = cell;
    spacer.c = U'\0';
    spacer.add_flag(CellFlags::WIDE_CHAR_SPACER);
    active_grid_[calc_index(cursor_x_ + offset, cursor_y_)] = spacer;
  }

  if (cursor_x_ + span >= width_) {
    cursor_x_ = width_ - 1;
    wrap_next_ = true;
  } else {
    cursor_x_ += span;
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
  if (active_grid_.empty()) { return;
}

  auto grid_size = static_cast<uint32_t>(active_grid_.size());
  uint32_t cur =
      std::min<uint32_t>(calc_index(cursor_x_, cursor_y_), grid_size);

  if (mode == 0) {
    std::fill(active_grid_.begin() + cur, active_grid_.end(), Cell());
  } else if (mode == 1) {
    uint32_t end_idx = std::min<uint32_t>(cur + 1, grid_size);
    std::fill(active_grid_.begin(), active_grid_.begin() + end_idx, Cell());
  } else if (mode == 2 || mode == 3) {
    std::fill(active_grid_.begin(), active_grid_.end(), Cell());
  }
}

void Screen::clear_line(uint8_t mode) {
  if (active_grid_.empty()) { return;
}

  auto grid_size = static_cast<uint32_t>(active_grid_.size());
  uint32_t row_start = calc_index(0, cursor_y_);
  uint32_t row_end = std::min<uint32_t>(row_start + width_, grid_size);
  uint32_t cur = std::min<uint32_t>(calc_index(cursor_x_, cursor_y_), row_end);

  if (mode == 0) {
    std::fill(active_grid_.begin() + cur, active_grid_.begin() + row_end,
              Cell());
  } else if (mode == 1) {
    uint32_t end_idx = std::min<uint32_t>(cur + 1, row_end);
    std::fill(active_grid_.begin() + row_start, active_grid_.begin() + end_idx,
              Cell());
  } else if (mode == 2) {
    std::fill(active_grid_.begin() + row_start, active_grid_.begin() + row_end,
              Cell());
  }
}

void Screen::delete_chars(uint16_t count) {
  wrap_next_ = false;
  const uint16_t delete_count = std::min<uint16_t>(count, width_ - cursor_x_);
  if (delete_count == 0) { return;
}

  const size_t row_start = static_cast<size_t>(cursor_y_) * width_;
  auto row_begin = active_grid_.begin() + row_start;
  std::move(row_begin + cursor_x_ + delete_count, row_begin + width_,
            row_begin + cursor_x_);
  std::fill(row_begin + width_ - delete_count, row_begin + width_, Cell());

  for (uint16_t col = 0; col < width_; ++col) {
    Cell& cell = active_grid_[row_start + col];
    if (cell.has_flag(CellFlags::WIDE_CHAR) &&
        (col + 1 >= width_ || !active_grid_[row_start + col + 1].has_flag(
                                  CellFlags::WIDE_CHAR_SPACER))) {
      cell = Cell();
    } else if (cell.has_flag(CellFlags::WIDE_CHAR_SPACER) &&
               (col == 0 || !active_grid_[row_start + col - 1].has_flag(
                                CellFlags::WIDE_CHAR))) {
      cell = Cell();
    }
  }
}

void Screen::resize(uint16_t width, uint16_t height) {
  uint16_t new_w = std::max<uint16_t>(1, width);
  uint16_t new_h = std::max<uint16_t>(1, height);

  auto resize_grid = [&](const std::vector<Cell>& grid) {
    std::vector<Cell> resized_grid(static_cast<size_t>(new_w) * new_h, Cell());
    const uint16_t copy_w = std::min(width_, new_w);
    const uint16_t copy_h = std::min(height_, new_h);
    for (uint16_t y = 0; y < copy_h; ++y) {
      const size_t old_row_start = static_cast<size_t>(y) * width_;
      const size_t new_row_start = static_cast<size_t>(y) * new_w;
      for (uint16_t x = 0; x < copy_w; ++x) {
        const size_t old_index = old_row_start + x;
        if (old_index >= grid.size()) { break;
}
        resized_grid[new_row_start + x] = grid[old_index];
      }
    }
    return resized_grid;
  };

  std::vector<Cell> new_grid = resize_grid(active_grid_);
  if (is_alt_screen) {
    save_active_grid_ = resize_grid(save_active_grid_);
    save_cursor_x_ = std::min<uint16_t>(save_cursor_x_, new_w - 1);
    save_cursor_y_ = std::min<uint16_t>(save_cursor_y_, new_h - 1);
  }

  width_ = new_w;
  height_ = new_h;
  active_grid_ = std::move(new_grid);
  move_cursor(cursor_x_, cursor_y_);
}

void Screen::dump_debug_json(const std::string& path) const {
  std::string tmp_path = path + ".tmp";
  std::ofstream out(tmp_path, std::ios::trunc);
  if (!out) { return;
}

  out << "{\n"
      << "  \"width\": " << width_ << ",\n"
      << "  \"height\": " << height_ << ",\n"
      << "  \"cursor_x\": " << cursor_x_ << ",\n"
      << "  \"cursor_y\": " << cursor_y_ << ",\n"
      << "  \"cells\": [\n";

  const size_t total = active_grid_.size();
  for (size_t i = 0; i < total; ++i) {
    const auto& cell = active_grid_[i];
    out << "    {\"c\":" << static_cast<uint32_t>(cell.c)
        << ",\"fg\":" << cell.fg << ",\"bg\":" << cell.bg
        << ",\"flags\":" << cell.flags << "}";
    if (i + 1 < total) { out << ",";
}
    out << "\n";
  }

  out << "  ]\n}\n";
  out.close();
  std::rename(tmp_path.c_str(), path.c_str());
}

void Screen::backup() {
  if (!this->is_alt_screen) {
    this->is_alt_screen = true;

    this->save_active_grid_ = std::move(this->active_grid_);
    this->save_scrollback_rows_ = std::move(this->scrollback_rows_);

    this->active_grid_.clear();
    this->active_grid_.resize(static_cast<size_type>(this->width_ * this->height_));
    this->scrollback_rows_.clear();

    this->save_cursor_x_ = this->cursor_x_;
    this->save_cursor_y_ = this->cursor_y_;
    this->save_cursor_visible_ = this->cursor_visible_;
    this->save_cursor_style_ = this->cursor_style_;

    move_cursor(0, 0);
  }
}

void Screen::recover() {
  if (this->is_alt_screen) {
    this->is_alt_screen = false;

    this->active_grid_ = std::move(this->save_active_grid_);
    this->scrollback_rows_ = std::move(this->save_scrollback_rows_);

    this->save_active_grid_.clear();
    this->save_scrollback_rows_.clear();

    this->cursor_visible_ = this->save_cursor_visible_;
    this->cursor_style_ = this->save_cursor_style_;
    move_cursor(this->save_cursor_x_, this->save_cursor_y_);
  }
}
}  // namespace sandpiper::terminal
