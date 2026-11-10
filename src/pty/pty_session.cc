#include <pty.h>
#include <pty/pty_session.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstdlib>
#include <iostream>

namespace sandpiper::pty {
pid_t pty::open() {
  // fork PTY and run shell (is not default, bash)
  // Set slave_pid and master_fd
  // Return: master_fd (error -1)
  pid_t pid = ::forkpty(&master_fd, nullptr, nullptr, nullptr);
  if (pid < 0) {
    std::cerr << "forkpty failed." << std::endl;
    std::exit(-1);
  } else if (pid == 0) {
    execlp("/bin/bash", "/bin/bash", nullptr);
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
