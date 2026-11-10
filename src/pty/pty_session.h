#ifndef PTY_PTY_SESSION_H
#define PTY_PTY_SESSION_H

#include <sys/wait.h>

namespace sandpiper::pty {
class pty {
 public:
  ~pty() { close(); }
  int open(const char* shell = nullptr);
  pid_t close();
  int get_master_fd() const { return master_fd; }

 private:
  int slave_pid;
  int master_fd;
};
}  // namespace sandpiper::pty

#endif
