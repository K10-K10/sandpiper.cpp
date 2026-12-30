// copyright (c) 2026 K10-K10

#ifndef SRC_PTY_PTY_SESSION_H_
#define SRC_PTY_PTY_SESSION_H_

#include <poll.h>
#include <sys/wait.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "support/logger/logger.h"
#include "terminal/parser.h"
#include "terminal/screen.h"

namespace sandpiper::pty {
class pty {
 public:
  pty(std::uint16_t cols, std::uint16_t rows)
      : slave_pid(-1),
        master_fd(-1),
        screen_(cols, rows),
        parser_(this->screen_, *this) {
    sandpiper::support::log.debug << "Pty initalized. Col: " << cols
                                  << " Rows: " << rows << std::endl;
  }
  ~pty() { close(); }
  int open(const char* shell = nullptr);
  pid_t close();
  int get_master_fd() const { return master_fd; }

  sandpiper::terminal::Screen& screen() { return this->screen_; }

  bool procsss_running() const;
  bool poll_once(bool& has_data);
  void write_input(const char* data, size_t len) const;
  void write_input(std::string_view sv);

  void resize(uint16_t cols, uint16_t rows);

  const sandpiper::terminal::Parser& parser() const { return parser_; }

 private:
  std::vector<pollfd> fds;
  pollfd stdin_pollfd;
  pollfd pty_pollfd;
  int slave_pid;
  int master_fd;
  std::string input_buffer_;
  sandpiper::terminal::Screen screen_;
  sandpiper::terminal::Parser parser_;
};
}  // namespace sandpiper::pty

#endif  // SRC_PTY_PTY_SESSION_H_
