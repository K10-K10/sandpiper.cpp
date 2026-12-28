// copyright (c) 2026 K10-K10

#include "support/config.h"

#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include "support/logger/logger.h"

namespace {
std::string trim(std::string_view sv) {
  auto is_space = [](unsigned char ch) { return std::isspace(ch); };
  while (!sv.empty() && is_space(static_cast<unsigned char>(sv.front()))) {
    sv.remove_prefix(1);
  }
  while (!sv.empty() && is_space(static_cast<unsigned char>(sv.back()))) {
    sv.remove_suffix(1);
  }
  return std::string(sv);
}

std::string unquote(std::string value) {
  if (value.size() >= 2 && ((value.front() == '"' && value.back() == '"') ||
                            (value.front() == '\'' && value.back() == '\''))) {
    value.erase(value.size() - 1, 1);
    value.erase(0, 1);
  }
  return value;
}

}  // namespace

std::pair<std::string, std::string> read_toml(const std::string& line,
                                              size_t line_no) {
  if (line.empty()) {
    return {"", ""};
  }
  const std::string trimmed = trim(line);
  if (trimmed.empty() || trimmed.front() == '#') {
    return {"", ""};
  }
  const size_t eq_pos = line.find('=');
  if (eq_pos == std::string::npos) {
    return {"", ""};
  }

  std::string key = trim(std::string_view(line).substr(0, eq_pos));
  std::string value = trim(std::string_view(line).substr(eq_pos + 1));

  if (key.empty() || value.empty()) {
    sandpiper::support::log.warning << "Config: empty key or value at "
                                    << config_file.string() << "(" << line_no
                                    << ")";
    return {"", ""};
  }

  return {key, unquote(value)};
}

void set_colours_theme(sandpiper::config::ColorConfig& config) {}

void update_config(const std::pair<std::string, std::string>& val,
                   sandpiper::config::Config& config) {
  std::string key = val.first;
  std::string value = val.second;
  try {
    if (key == "font_path") {
      config.font.path = value;
    } else if (key == "font_size") {
      config.font.size = std::stoul(value);
    } else if (key == "window_width") {
      config.window.width = std::stoul(value);
    } else if (key == "window_height") {
      config.window.height = std::stoul(value);
    } else if (key == "window_title") {
      config.window.title = value;
    } else if (key == "scrollback_lines") {
      config.terminal.scrollback_lines = std::stoull(value);
    } else if (key == "shell") {
      config.terminal.shell = value;
    } else if (key == "theme") {
      config.colors.theme = value;
    } else {
      sandpiper::support::log.warning
          << "Config error: unregistered configuration." << std::endl;
    }
  } catch (const std::exception& e) {
    sandpiper::support::log.warning
        << "Config error: unregistered configuration '" << key << "'"
        << std::endl;
  }
}

sandpiper::config::Config sandpiper::config::load() {
  const char* home = std::getenv("HOME");
  if (!home) {
    return sandpiper::config::Config();
  }
  const std::filesystem::path config_file =
      std::filesystem::path(home) / ".config/sandpiper/config";
  if (!std::filesystem::is_regular_file(config_file)) {
    sandpiper::support::log.info
        << "The configuration file ~/.config/sandpiper/config does not exist."
        << std::endl;
    return sandpiper::config::Config();
  }
  std::ifstream file(config_file);
  if (!file) {
    sandpiper::support::log.info
        << "The configuration file ~/.config/sandpiper/config does not exist."
        << std::endl;
    return sandpiper::config::Config();
  }
  sandpiper::config::Config config;
  std::string line;
  std::pair<std::string, std::string> val;
  size_t line_num = 0;
  while (file && std::getline(file, line)) {
    ++line_num;
    auto val = read_toml(line, line_num);
    if (val.first.empty()) continue;
    update_config(val, config);
  }
  return config;
}
