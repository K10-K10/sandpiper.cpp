// SPDX-FileCopyrightText: 2026 K10-K10
// SPDX-License-Identifier: MIT

#include <iostream>

#include "ui/window.h"

int main() {
  sandpiper::ui::Window window(600, 200, "test");
  if (window.open_window() != 0) {
    return 1;
  }

  // FT_Library ft;
  // if (FT_Init_FreeType(&ft)) {
  //   std::cerr << "Failed to initialize FreeType" << std::endl;
  //   return -1;
  // }
  // FT_Done_FreeType(ft);

  while (window.runnning()) {
    window.begin_frame();
    window.end_frame();
  }
  window.close_window();
  return 0;
}
