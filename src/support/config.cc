// copyright (c) 2026 K10-K10

#include "support/config.h"

#include <array>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <variant>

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
    sandpiper::support::log.warning
        << "Config: empty key or value at ~/.config/sandpiper/config" << "("
        << line_no << ")" << std::endl;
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
          << "Configuration error: unregistered configuration." << std::endl;
    }
  } catch (const std::exception& e) {
    sandpiper::support::log.warning
        << "Configuration error: unregistered configuration '" << key << "'"
        << std::endl;
  }
}

bool exist_font_path(const std::string& path) {
  return (std::filesystem::is_regular_file(path));
}

std::string get_default_mono_font_path() {
  std::array<char, 256> buffer;
  std::string result;
  FILE* pipe = popen("fc-match -f \"%{file}\\n\" monospace", "r");
  if (!pipe) {
    return "";
  }
  while (fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
    result += buffer.data();
  }
  pclose(pipe);
  if (!result.empty() && result.back() == '\n') {
    result.pop_back();
  }
  return result;
}

namespace sandpiper::config {

namespace {

using FieldPtr = std::variant<std::string*, uint16_t*, uint32_t*, size_t*>;

std::unordered_map<std::string_view, FieldPtr> make_fields(Config& cfg) {
  return {
      {"font_path", &cfg.font.path},
      {"font_fallback_path", &cfg.font.fallback_path},
      {"font_size", &cfg.font.size},
      {"window_width", &cfg.window.width},
      {"window_height", &cfg.window.height},
      {"window_title", &cfg.window.title},
      {"shell", &cfg.terminal.shell},
      {"scrollback_lines", &cfg.terminal.scrollback_lines},
      {"default_bg", &cfg.colors.default_bg},
      {"default_fg", &cfg.colors.default_fg},
      {"cursor", &cfg.colors.cursor},
      {"theme", &cfg.colors.theme},
  };
}

std::string to_string(const FieldPtr& ptr) {
  return std::visit(
      [](auto* p) -> std::string {
        using T = std::decay_t<decltype(*p)>;
        if constexpr (std::is_same_v<T, std::string>) {
          return "\"" + *p + "\"";
        } else if constexpr (std::is_same_v<T, uint32_t>) {
          std::ostringstream oss;
          oss << "0x" << std::uppercase << std::hex << std::setw(6)
              << std::setfill('0') << *p;
          return oss.str();
        } else {
          return std::to_string(*p);
        }
      },
      ptr);
}

}  // namespace

bool set_value(Config& config, std::string_view key, std::string_view value) {
  auto fields = make_fields(config);
  auto it = fields.find(key);
  if (it == fields.end()) return false;

  std::visit(
      [value](auto* p) {
        using T = std::decay_t<decltype(*p)>;
        if constexpr (std::is_same_v<T, std::string>) {
          *p = std::string(value);
        } else if constexpr (std::is_same_v<T, uint16_t>) {
          *p =
              static_cast<uint16_t>(std::stoul(std::string(value), nullptr, 0));
        } else if constexpr (std::is_same_v<T, uint32_t>) {
          *p =
              static_cast<uint32_t>(std::stoul(std::string(value), nullptr, 0));
        } else if constexpr (std::is_same_v<T, size_t>) {
          *p = static_cast<size_t>(std::stoull(std::string(value), nullptr, 0));
        }
      },
      it->second);
  return true;
}

std::string get_value(const Config& config, std::string_view key) {
  auto fields = make_fields(const_cast<Config&>(config));
  auto it = fields.find(key);
  if (it == fields.end()) return "";
  return to_string(it->second);
}

std::string format_all(const Config& config) {
  auto fields = make_fields(const_cast<Config&>(config));
  std::string out;
  for (const auto& [key, ptr] : fields) {
    out += std::string(key) + " = " + to_string(ptr) + "\n";
  }
  return out;
}
}  // namespace sandpiper::config

void sandpiper::config::check_config(sandpiper::config::Config& config) {
  if (config.font.size <= 1) {
    sandpiper::support::log.warning
        << "Configuration error: font_size must be 1 or greater." << std::endl;
    config.font.size = 16;
  }
  if (!exist_font_path(config.font.path)) {
    sandpiper::support::log.warning
        << "Configuration error: The specified font_path does not exist."
        << std::endl;
    config.font.path = get_default_mono_font_path();
  }
  if (!config.font.fallback_path.empty() &&
      !exist_font_path(config.font.fallback_path)) {
    sandpiper::support::log.warning << "Configuration error: The specified "
                                       "font_fallback_path does not exist. The "
                                       "value cleared."
                                    << std::endl;
    config.font.fallback_path.clear();
  }
  // TODO: impl continue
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
  check_config(config);
  return config;
}
