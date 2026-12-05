#ifndef SUPPORT_LOGGER_H_
#define SUPPORT_LOGGER_H_

#include <chrono>
#include <cstdint>
#include <fstream>
#include <string_view>
#include <vector>

namespace sandpiper::support {
namespace logger {
enum class type : uint8_t {
  info = 0,
  warning = 1,
  error = 2,
};
}

class Logger {
 public:
  Logger(bool flag_debug_print = true, bool flag_debug_file = true,
         sandpiper::support::logger::type logging_level =
             sandpiper::support::logger::type::info) {
    if (!this->is_exist_instance_) {
      activate_debug_print(flag_debug_print);
      activate_debug_file(flag_debug_file);
      set_logging_level(logging_level);
      ofs_.open("~/.config/sandpiper/log.txt", std::ios::out);
      this->is_exist_instance_ = true;
    }
  };

  ~Logger() {
    if (ofs_.is_open()) {
      ofs_.close();
    }
  };

 private:
  void activate_debug_print(bool flag = true);
  void activate_debug_file(bool flag = true);
  void set_logging_level(sandpiper::support::logger::type type);

  void commit(sandpiper::support::logger::type, const std::string& msg);

  class LogStream {
   public:
    LogStream(sandpiper::support::Logger* par,
              sandpiper::support::logger::type type)
        : par_(par), type_(type) {};
    ~LogStream() { this->par_->commit(type_, buffer_); }
    template <typename T>
    LogStream& operator<<(const T& val);

   private:
    sandpiper::support::logger::type type_;
    sandpiper::support::Logger* par_;
    std::string buffer_;
  };

 public:
  LogStream info{this, sandpiper::support::logger::type::info};
  LogStream warning{this, sandpiper::support::logger::type::warning};
  LogStream error{this, sandpiper::support::logger::type::error};

 private:
  struct LogEntry {
    std::chrono::system_clock::time_point timestamp;
    logger::type level;
    std::string message;
  };
  std::ofstream ofs_;
  uint8_t logging_level_ = 0;
  bool is_activate_print_ = true, is_activate_file_ = true;
  std::vector<LogEntry> logs_;

  inline static bool is_exist_instance_ = false;
};
}  // namespace sandpiper::support

#endif
