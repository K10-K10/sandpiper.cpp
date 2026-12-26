#include <sys/ioctl.h>

#include <cassert>
#include <iostream>
#include <vector>

#include "pty/pty_session.h"
#include "terminal/parser.h"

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

  sandpiper::terminal::Screen alternate_screen(2, 4);
  alternate_screen.move_cursor(1, 3);
  alternate_screen.backup();
  alternate_screen.resize(4, 2);
  alternate_screen.recover();
  assert(alternate_screen.active_grid().size() == 8);
  alternate_screen.put_char(make_cell('R'));
  assert(alternate_screen.at(1, 1).c == U'R');

  sandpiper::pty::pty parser_pty(4, 3);
  sandpiper::terminal::Parser parser(parser_pty.screen(), parser_pty);
  parser.feed("abcd");
  parser.feed("\x1b[1D");
  parser.feed("X");
  assert(parser_pty.screen().at(2, 0).c == U'X');
  assert(parser_pty.screen().at(3, 0).c == U'd');
  parser.feed("\x1b[2;3H");
  assert(parser_pty.screen().cursor_x() == 2);
  assert(parser_pty.screen().cursor_y() == 1);
  parser.feed("\x1b[0C");
  assert(parser_pty.screen().cursor_x() == 3);
  parser.feed("\x1b[3D");
  assert(parser_pty.screen().cursor_x() == 0);
  parser.feed("\x1b[65535C");
  assert(parser_pty.screen().cursor_x() == 3);
  parser.feed("\x1b[65535D");
  assert(parser_pty.screen().cursor_x() == 0);
  parser.feed("\x1b[2G");
  assert(parser_pty.screen().cursor_x() == 1);
  parser.feed("\x1b[3d");
  assert(parser_pty.screen().cursor_y() == 2);
  parser.feed("\x1b[2 q");
  assert(parser_pty.screen().cursor_style() ==
         sandpiper::terminal::CursorStyle::BLOCK);
  parser.feed("\x1b[0 q");
  assert(parser_pty.screen().cursor_style() ==
         sandpiper::terminal::CursorStyle::BAR);
  parser.feed("\x1b[4 q");
  assert(parser_pty.screen().cursor_style() ==
         sandpiper::terminal::CursorStyle::UNDERLINE);
  parser.feed("\x1b[?1049h\x1b[5 q\x1b[?1049l");
  assert(parser_pty.screen().cursor_style() ==
         sandpiper::terminal::CursorStyle::UNDERLINE);
  parser.feed(
      "\x1b[2 q\x1b"
      "c");
  assert(parser_pty.screen().cursor_style() ==
         sandpiper::terminal::CursorStyle::BAR);
  parser.feed("\x1b[2;3H\x1b[s\x1b[1;1H\x1b[u");
  assert(parser_pty.screen().cursor_x() == 2);
  assert(parser_pty.screen().cursor_y() == 1);

  sandpiper::pty::pty delete_pty(5, 1);
  sandpiper::terminal::Parser delete_parser(delete_pty.screen(), delete_pty);
  delete_parser.feed("ABCDE\x1b[2G\x1b[2P");
  assert(delete_pty.screen().at(0, 0).c == U'A');
  assert(delete_pty.screen().at(1, 0).c == U'D');
  assert(delete_pty.screen().at(2, 0).c == U'E');
  assert(delete_pty.screen().at(3, 0).c == U' ');
  assert(delete_pty.screen().at(4, 0).c == U' ');

  sandpiper::pty::pty wide_pty(4, 2);
  sandpiper::terminal::Parser wide_parser(wide_pty.screen(), wide_pty);
  wide_parser.feed("abcd\xE7\x95\x8C");
  assert(wide_pty.screen().at(0, 1).c == U'\u754C');
  assert(wide_pty.screen().at(0, 1).has_flag(CellFlags::WIDE_CHAR));
  assert(wide_pty.screen().at(1, 1).has_flag(CellFlags::WIDE_CHAR_SPACER));

  sandpiper::pty::pty pty(90, 30);
  const int master_fd = pty.open("/bin/sh");
  assert(master_fd >= 0);

  struct winsize ws{};
  assert(ioctl(master_fd, TIOCGWINSZ, &ws) == 0);
  assert(ws.ws_col == 90 && ws.ws_row == 30);

  pty.resize(120, 40);
  assert(pty.screen().width() == 120 && pty.screen().height() == 40);
  assert(ioctl(master_fd, TIOCGWINSZ, &ws) == 0);
  assert(ws.ws_col == 120 && ws.ws_row == 40);
  pty.close();
  return 0;
}
