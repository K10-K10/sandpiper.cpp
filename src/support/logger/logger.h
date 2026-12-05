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
      ofs_ = std::ofstream("~/.config/sandpiper/log.txt");
      this->is_exist_instance_ = true;
    }
  };

  ~Logger();

 private:
  void activate_debug_print(bool flag = true);
  void activate_debug_file(bool flag = true);
  void set_logging_level(sandpiper::support::logger::type type);

  class LogStream {
   public:
    LogStream();
    template <typename T>
    LogStream& operator<<(const T& val);
  };

 public:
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
