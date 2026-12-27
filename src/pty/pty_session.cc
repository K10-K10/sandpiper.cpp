// copyright (c) 2026 K10-K10

#include <poll.h>
#include <pty.h>
#include <pty/pty_session.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string_view>

#include "command/command.h"
#include "support/logger/logger.h"
#include "terminal/parser.h"
#include "terminal/screen.h"

namespace sandpiper::pty {
int pty::open(const char* shell) {
  // fork PTY and run shell (user default shell)
  // Set slave_pid and master_fd
  // Return: master_fd (error -1)
  struct winsize ws{};
  ws.ws_col = screen_.width();
  ws.ws_row = screen_.height();
  pid_t pid = ::forkpty(&master_fd, nullptr, nullptr, &ws);
  if (pid < 0) {
    master_fd = -1;
    slave_pid = -1;
    return -1;
  }
  if (pid == 0) {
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

bool pty::poll_once(bool& has_data) {
  has_data = false;
  if (master_fd < 0) return false;
  struct pollfd pfd{};
  pfd.fd = master_fd;
  pfd.events = POLLIN;

  int res = poll(&pfd, 1, 0);
  if (res < 0) {
    if (errno == EINTR) return true;
    return false;
  }

  if (pfd.revents & POLLIN) {
    char buffer[4096];
    ssize_t read_size = read(master_fd, buffer, sizeof(buffer));
    if (read_size > 0) {
      has_data = true;
      this->parser_.feed(
          std::string_view(buffer, static_cast<size_t>(read_size)));
    } else if (read_size == 0) {
      return false;
    } else if (errno != EAGAIN && errno != EWOULDBLOCK) {
      return false;
    }
  }

  if (pfd.revents & (POLLHUP | POLLERR | POLLNVAL)) {
    return false;
  }

  return true;
}
int pty::close() {
  if (slave_pid <= 0 && master_fd < 0) return 0;

  if (slave_pid > 0) {
    std::string path = "/proc/" + std::to_string(this->slave_pid) + "/task/" +
                       std::to_string(this->slave_pid) + "/children";
    std::ifstream ifs(path);
    if (ifs.is_open() && ifs.peek() != std::ifstream::traits_type::eof()) {
      sandpiper::support::log.error << "Child process still running."
                                    << std::endl;
    }
    kill(slave_pid, SIGHUP);
  }

  if (master_fd >= 0) {
    ::close(master_fd);
    master_fd = -1;
  }

  int status = 0;
  if (slave_pid > 0) {
    bool exited = false;
    for (int i = 0; i < 20; ++i) {
      pid_t ret = waitpid(slave_pid, &status, WNOHANG);
      if (ret == slave_pid || ret < 0) {
        exited = true;
        break;
      }
      usleep(10000);
    }
    if (!exited) {
      kill(slave_pid, SIGKILL);
      waitpid(slave_pid, &status, 0);
    }
    slave_pid = -1;
  }
  return status;
}

void sandpiper::pty::pty::write_input(const char* data, size_t len) {
  if (master_fd < 0 || len == 0) return;
  bool handled_custom_command = false;
  for (size_t i = 0; i < len; ++i) {
    const unsigned char ch = static_cast<unsigned char>(data[i]);

    if (ch == 0x1b) {
      break;
    }
    if (ch == '\r' || ch == '\n') {
      if (sandpiper::command::exec(this->input_buffer_, this->parser_)) {
        handled_custom_command = true;
      }
      this->input_buffer_.clear();
    } else if (ch == '\b' || ch == 0x7f) {
      if (!this->input_buffer_.empty()) {
        this->input_buffer_.pop_back();
      }
    } else if (ch == '\x03' || ch == '\x15') {
      this->input_buffer_.clear();
    } else if (ch == '\x17') {
      while (!this->input_buffer_.empty() &&
             this->input_buffer_.back() == ' ') {
        this->input_buffer_.pop_back();
      }
      while (!this->input_buffer_.empty() &&
             this->input_buffer_.back() != ' ') {
        this->input_buffer_.pop_back();
      }
    } else if (ch >= 0x20) {
      this->input_buffer_.push_back(static_cast<char>(ch));
    }
  }
  if (handled_custom_command) {
    const char cancel = '\x03';
    ssize_t res = write(master_fd, &cancel, 1);
    (void)res;
    return;
  }

  ssize_t res = write(master_fd, data, len);
  (void)res;
}

void sandpiper::pty::pty::write_input(std::string_view sv) {
  write_input(sv.data(), sv.size());
}

void sandpiper::pty::pty::resize(uint16_t cols, uint16_t rows) {
  this->screen_.resize(cols, rows);
  if (master_fd >= 0) {
    struct winsize ws{};
    ws.ws_col = cols;
    ws.ws_row = rows;
    ioctl(master_fd, TIOCSWINSZ, &ws);
  }
}

}  // namespace sandpiper::pty
