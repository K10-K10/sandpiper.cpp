#ifndef PTY_PTY_SESSION_H
#define PTY_PTY_SESSION_H

#include <poll.h>
#include <sys/wait.h>

#include <vector>

namespace sandpiper::pty {
class pty {
 public:
  ~pty() { close(); }
  int open(const char* shell = nullptr);
  pid_t close();
  int get_master_fd() const { return master_fd; }

  int run_loop();
  int write_input();

 private:
  std::vector<pollfd> stdin_fds;
  std::vector<pollfd> pty_fds;
  pollfd stdin_pollfd;
  pollfd pty_pollfd;
  int slave_pid;
  int master_fd;
};
}  // namespace sandpiper::pty

#endif
