#include <csignal>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "pty/pty_session.h"
#include "terminal/screen.h"
#include "ui/render.h"
#include "ui/window.h"

constexpr const char* FONT_PATH =
    "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf";

std::vector<sandpiper::terminal::Cell> return_cell(std::string str, uint32_t fg,
                                                   uint32_t bg) {
  std::vector<sandpiper::terminal::Cell> vec;
  for (char c : str) {
    sandpiper::terminal::Cell cell;
    cell.c = c;
    cell.fg = fg;
    cell.bg = bg;
    vec.push_back(cell);
  }
  return vec;
}

int main() {
  std::cout << "Init" << std::endl;
  sandpiper::pty::pty pty(800, 500);
  pty.open();
  sandpiper::ui::Window window(800, 500, "Hello! Everyone");
  sandpiper::terminal::Screen screen(800, 500);
  sandpiper::ui::Render render;
  std::cout << "Instanced" << std::endl;
  window.open_window();
  render.setup(FONT_PATH, 16, 800, 500);
  std::cout << "Init succeeded" << std::endl;
  while (window.running()) {
    window.begin_frame();
    screen.insert(1, 1,
                  return_cell("Hello, Sandpiper Terminal", 0x50FA7B, 0x111111));
    screen.insert(2, 2, return_cell("First line", 0xF8F8F2, 0xBBBBBB));
    screen.insert(3, 3, return_cell("Second line", 0xEAEA00, 0x444444));
    render.draw_line(400, 0, 400, 500, 0x00FF00);
    render.render(screen);
    window.end_frame();
    if (!pty.poll_once()) break;
  }
  pty.close();
  window.close_window();
  return 0;
}
