// copyright (c) 2026 K10-K10
#include "support/logger/logger.h"

#include <chrono>
#include <fstream>
#include <iostream>
#include <mutex>
#include <string>

namespace sandpiper::support {
void sandpiper::support::Logger::commit(sandpiper::support::logger::type type,
                                        const std::string& msg) {
  std::lock_guard<std::mutex> lock(this->mtx);
  if (type < this->logging_level_ || msg.empty()) {
    return;
  }
  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch())
                .count();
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
  if (this->is_activate_print_) {
    std::cout << "[" << ms << "]" << " [" << type_name << "] " << msg
              << std::endl;
  }
  if (this->is_activate_file_) {
    if (this->ofs_.is_open()) {
      this->ofs_ << "[" << ms << "]"
                 << " [" << name << "] " << msg << std::endl;
    }
  }
  return;
}
}  // namespace sandpiper::support
