#include <iostream>
#include <vector>

#include "pty/pty_session.h"

int main() {
  using sandpiper::terminal::Cell;
  using sandpiper::terminal::CellFlags;

  auto make_cell = [](char32_t ch, bool wrap = false) {
    Cell cell;
    cell.c = ch;
    if (wrap) {
      cell.add_flag(CellFlags::WRAP);
    }
    return cell;
  };

  sandpiper::terminal::Screen screen(2, 3);

  screen.insert(0, 0,
                {make_cell('A'), make_cell('a'), make_cell('B'), make_cell('b'),
                 make_cell('C', true), make_cell('c')});

  auto sc = screen.active_grid();
  std::cout << static_cast<char>(sc[0].c) << std::endl;
  screen.move_cursor(1, 2);
  return 0;
}
