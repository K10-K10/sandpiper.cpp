#include "terminal/screen.h"

#include <cstdint>
#include <vector>

namespace sandpiper::terminal {
void Screen::resize(uint16_t width, uint16_t height) {
  std::vector<Cell> new_grid(width * height, Cell());
  uint16_t current_y = height - 1;
  bool bigger = width >= this->width_;
  uint16_t start_x = bigger ? width - 1 : this->width_ - width - 1;
  for (uint16_t y = this->height_ - 1; y >= 0; --y) {
    for (uint16_t x = this->width_; x >= 0; --x) {
    }
  }
}
}  // namespace sandpiper::terminal
