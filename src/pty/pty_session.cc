#include <poll.h>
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
    const char* shell_ = shell;
    if (shell_ == nullptr) {
      shell_ = std::getenv("SHELL");
    }
    if (shell_ == nullptr) {
      shell_ = "/bin/bash";
    }
    execlp(shell_, shell_, nullptr);
    perror("execlp failed");
    ::_exit(1);
  } else {
    this->fds.clear();
    this->stdin_pollfd.fd = 0;
    this->stdin_pollfd.events = POLLIN;
    this->fds.push_back(this->stdin_pollfd);
    this->pty_pollfd.fd = master_fd;
    this->pty_pollfd.events = POLLIN;
    this->fds.push_back(pty_pollfd);
    slave_pid = pid;
    return master_fd;
  }
  return -1;
}

int pty::run_loop() {
  // observe poll, and read & write
  // Return: when shell finished, return 0
  while (true) {
    int res = poll(fds.data(), fds.size(), -1);
    if (res <= 0) {
      continue;
    }
    char buffer[1024];
    if (fds[0].revents & POLLIN) {
      // stdin
      ssize_t read_size = read(0, buffer, 1023);
      if (read_size > 0) write(master_fd, buffer, read_size);
    }
    if (fds[1].revents & POLLIN) {
      // pty
      ssize_t read_size = read(master_fd, buffer, 1023);
      if (read_size > 0) write(1, buffer, read_size);
      if (read_size <= 0) {
        std::cout << "read_size <= 0" << std::endl;
        break;
      }
    }
    if (fds[1].revents & (POLLHUP | POLLERR | POLLNVAL)) {
      std::cout << "SHELL closed." << std::endl;
      break;
    }
  }
  return 0;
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
