#include "terminal/screen.h"

#include <cstdint>
#include <vector>

namespace sandpiper::terminal {
void Screen::resize(uint16_t width, uint16_t height) {
  // TODO: Insert from backforward
  std::vector<Cell> new_grid(width * height, Cell());
  uint16_t current_x = 0, current_y = 0;
  uint16_t start_pos = 0;

  if (width * height < this->width_ * this->height_) {
  }

  for (int y = 0; y < this->height_; ++y) {
    for (int x = 0; x < this->width_; ++x) {
      int size = insert_cell(new_grid, current_x, current_y,
                             this->grid_[y * this->width_ + x]);
      if (size) {
        current_x = size;
        ++current_y;
      }
    }
  }
}
}  // namespace sandpiper::terminal
