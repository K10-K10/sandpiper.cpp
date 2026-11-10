// copyright (c) 2026 K10-K10
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "pty/pty_session.h"

int main() {
  sandpiper::pty::pty pty;
  int fd = pty.open();
  const char* c = "echo $0\n";
  write(fd, c, 8);
  char buffer[1024];
  while (true) {
    ssize_t bytes_read = read(fd, buffer, 1023);
    if (bytes_read > 0) {
      std::cout << "bytes:" << bytes_read << std::endl;
      buffer[bytes_read] = '\0';
      std::cout << "buff:" << buffer << std::endl;
    }
    if (bytes_read == 0) {
      break;
    } else {
      buffer[bytes_read] = '\0';
      std::cout << "Error:" << buffer << std::endl;
    }
  }
  pty.close();
  return 0;
}
