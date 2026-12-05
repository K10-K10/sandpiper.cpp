#ifndef SUPPORT_LOGGER_H_
#define SUPPORT_LOGGER_H_

#include <cstdint>
#include <fstream>
#include <iostream>
#include <string_view>
#include <utility>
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
    activate_debug_print(flag_debug_print);
    activate_debug_file(flag_debug_file);
    set_logging_level(logging_level);
    ofs = std::ofstream("~/.config/sandpiper/log.txt");
  };

  ~Logger();

 private:
  void activate_debug_print(bool flag = true);
  void activate_debug_file(bool flag = true);
  void set_logging_level(sandpiper::support::logger::type type);

 private:
  std::ofstream ofs;
  uint8_t logging_level = 0;
  bool is_activate_print = true, is_activate_file = true;
  std::vector<std::pair<sandpiper::support::logger::type, std::string_view>>
      logs;
};
}  // namespace sandpiper::support

#endif
