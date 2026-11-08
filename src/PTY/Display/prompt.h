#ifndef DISPLAY_PROMPT_H
#define DISPLAY_PROMPT_H

#include <string>

namespace sandpiper::display {
class Prompt {
 public:
  Prompt() = default;
  ~Prompt() = default;

  void set_prompt_separator(const std::string& separator);
  std::string get_prompt() const;

 private:
  std::string prompt_separator_ = "";
}
}  // namespace sandpiper::display

#endif
