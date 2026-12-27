// copyright (c) 2026 K10-K10
#include "support/logger/logger.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <mutex>
#include <string>

namespace sandpiper::support {
void sandpiper::support::Logger::commit(sandpiper::support::logger::type type,
                                        const std::string& msg) {
  std::lock_guard<std::mutex> lock(this->mtx);
  if (type < std::min(this->f_logging_level_, this->p_logging_level_) ||
      msg.empty()) {
    return;
  }
  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch())
                .count();
  std::time_t seconds = ms / 1000;
  int remainder_ms = ms % 1000;
  std::tm* tm_info = std::localtime(&seconds);
  std::string type_name, name;
  if (type == sandpiper::support::logger::type::debug) {
    type_name = "\e[32mDBUG\e[0m";
    name = "DBUG";
  } else if (type == sandpiper::support::logger::type::info) {
    type_name = "\e[36mINFO\e[0m";
    name = "INFO";
  } else if (type == sandpiper::support::logger::type::warning) {
    type_name = "\e[33mWARN\e[0m";
    name = "WARN";
  } else if (type == sandpiper::support::logger::type::error) {
    type_name = "\e[31mERRO\e[0m";
    name = "ERRO";
  }
  if (this->is_activate_print_ && type >= this->p_logging_level_) {
    std::cout << "[" << std::put_time(tm_info, "%Y-%m-%d %H:%M:%S") << '.'
              << std::setfill('0') << std::setw(3) << remainder_ms << "]"
              << " [" << type_name << "] " << msg << std::endl;
  }
  if (this->is_activate_file_ && type >= this->f_logging_level_) {
    if (this->ofs_.is_open()) {
      this->ofs_ << "[" << std::put_time(tm_info, "%Y-%m-%d %H:%M:%S") << '.'
                 << std::setfill('0') << std::setw(3) << remainder_ms << "]"
                 << " [" << name << "] " << msg << std::endl;
    }
  }
  return;
}
}  // namespace sandpiper::support
