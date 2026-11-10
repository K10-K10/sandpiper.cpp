#include <pty.h>
#include <pty/pty_session.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstdlib>
#include <iostream>

namespace sandpiper::pty {
int pty::open(const char* shell) {
  // fork PTY and run shell (user default shell)
  // Set slave_pid and master_fd
  // Return: master_fd (error -1)
  pid_t pid = ::forkpty(&master_fd, nullptr, nullptr, nullptr);
  if (pid < 0) {
    std::cerr << "forkpty failed." << std::endl;
    std::exit(-1);
  } else if (pid == 0) {
    const char* shell_;
    if (shell == nullptr) {
      shell_ = std::getenv("SHELL");
    }
    if (shell_ == nullptr) {
      shell_ = "/bin/bash";
    }
    execlp(shell_, shell_, nullptr);
    std::cerr << "execlp failed." << std::endl;
    ::_exit(1);
  } else {
    slave_pid = pid;
    return master_fd;
  }
  return -1;
}

int pty::close() {
  // Close master
  // Kill slave and wait complete close
  // Return: close status
  kill(slave_pid, SIGHUP);
  ::close(master_fd);
  int status;
  waitpid(slave_pid, &status, 0);
  return status;
}

}  // namespace sandpiper::pty
