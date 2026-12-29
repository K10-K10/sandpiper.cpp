// copyright (c) 2026 K10-K10
#ifndef SRC_SUPPORT_LOGGER_LOGGER_H_
#define SRC_SUPPORT_LOGGER_LOGGER_H_

#include <chrono>
#include <concepts>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace sandpiper::support {
std::string escape_for_log(std::string_view input);

namespace logger {
enum class type : uint8_t {
  debug = 0,
  info = 1,
  warning = 2,
  error = 3,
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
      set_print_logging_level(logging_level);
      set_file_logging_level(logging_level);
      std::filesystem::path log_dir;
      const char* home = std::getenv("XDG_STATE_HOME");
      if (!home) {
        home = std::getenv("HOME");
        log_dir =
            std::filesystem::path(home) / ".local" / "state" / "sandpiper";
      } else {
        log_dir = std::filesystem::path(home) / "sandpiper";
      }
      if (home) {
        std::filesystem::create_directories(log_dir);
        ofs_.open(log_dir / "sandpiper.log", std::ios::out | std::ios::trunc);
      }
      this->is_exist_instance_ = true;
    }
  }

  ~Logger() {
    if (ofs_.is_open()) {
      ofs_.close();
    }
  }

  void activate_debug_print(bool flag = true) {
    this->is_activate_print_ = flag;
  }
  void activate_debug_file(bool flag = true) { this->is_activate_file_ = flag; }
  void set_print_logging_level(sandpiper::support::logger::type type) {
    this->p_logging_level_ = type;
  }
  void set_file_logging_level(sandpiper::support::logger::type type) {
    this->f_logging_level_ = type;
  }

 private:
  void commit(sandpiper::support::logger::type, const std::string& msg);

  class LogStream {
   public:
    LogStream(Logger* parent, logger::type level)
        : parent_(parent), level_(level) {}

    template <typename T>
    LogStream& operator<<(const T& value) {
      buffer_ << value;
      if constexpr (std::is_same_v<T, char>) {
        if (value == '\n') flush();
      }
      return *this;
    }

    LogStream& operator<<(std::ostream& (*manip)(std::ostream&)) {
      buffer_ << manip;
      if (manip == static_cast<std::ostream& (*)(std::ostream&)>(std::endl)) {
        flush();
      }
      return *this;
    }

    template <typename T>
    LogStream& operator<<(const std::vector<T>& v) {
      buffer_ << '{';
      for (size_t i = 0; i < v.size(); ++i) {
        if (i > 0) {
          buffer_ << ", ";
        }
        buffer_ << v[i];
      }
      buffer_ << '}';
      return *this;
    }

    ~LogStream() { flush(); }

   private:
    void flush() {
      std::string msg = buffer_.str();
      if (!msg.empty()) {
        if (msg.back() == '\n') msg.pop_back();
        if (parent_) {
          parent_->commit(level_, msg);
        }
        buffer_.str("");
        buffer_.clear();
      }
    }
    Logger* parent_;
    logger::type level_;
    std::ostringstream buffer_;
  };

 public:
  LogStream debug{this, sandpiper::support::logger::type::debug};
  LogStream info{this, sandpiper::support::logger::type::info};
  LogStream warning{this, sandpiper::support::logger::type::warning};
  LogStream error{this, sandpiper::support::logger::type::error};

 private:
  std::mutex mtx;
  struct LogEntry {
    std::chrono::system_clock::time_point timestamp;
    logger::type level;
    std::string message;
  };
  std::ofstream ofs_;
  sandpiper::support::logger::type p_logging_level_ =
      sandpiper::support::logger::type::info;
  sandpiper::support::logger::type f_logging_level_ =
      sandpiper::support::logger::type::info;
  bool is_activate_print_ = true, is_activate_file_ = true;

  inline static bool is_exist_instance_ = false;
};

inline Logger log(true, true, sandpiper::support::logger::type::info);
}  // namespace sandpiper::support

#endif  // SRC_SUPPORT_LOGGER_LOGGER_H_
