// copyright (c) 2026 K10-K10
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "pty/pty_session.h"

int main() {
  sandpiper::pty::pty pty;
  pty.open();
  pty.run_loop();
  return 0;
}
