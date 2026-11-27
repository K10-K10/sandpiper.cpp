#ifndef PTY_PTY_SESSION_H
#define PTY_PTY_SESSION_H

#include <poll.h>
#include <sys/wait.h>

#include <cstdint>
#include <vector>

#include "terminal/screen.h"

namespace sandpiper::pty {
class pty {
 public:
  pty(std::uint16_t cols, std::uint16_t rows) : screen_(cols, rows) {}
  ~pty() { close(); }
  int open(const char* shell = nullptr);
  pid_t close();
  int get_master_fd() const { return master_fd; }

  bool poll_once();
  int write_input();

 private:
  std::vector<pollfd> fds;
  pollfd stdin_pollfd;
  pollfd pty_pollfd;
  int slave_pid;
  int master_fd;
  sandpiper::terminal::Screen screen_;
};
}  // namespace sandpiper::pty

#endif
