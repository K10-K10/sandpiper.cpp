#ifndef SANDPIPER_UI_RENDER_H_
#define SANDPIPER_UI_RENDER_H_

#include "terminal/screen.h"

namespace sandpiper::ui {
class Render {
  Render() = default;
  ~Render();

  Render(const Render&) = delete;
  Render& operator=(const Render&) = delete;
  bool setup();

  void render(const sandpiper::terminal::Screen& screen);

 private:
};
}  // namespace sandpiper::ui

#endif
