// copyright (c) 2026 K10-K10

#include <algorithm>
#include <csignal>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "pty/pty_session.h"
#include "support/logger/logger.h"
#include "ui/render.h"
#include "ui/window.h"

constexpr const char* FONT_PATH =
    "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf";

namespace {

struct AppContext {
  sandpiper::ui::Render* render;
  sandpiper::pty::pty* pty;
  bool needs_redraw = true;
  std::size_t scrollback_offset = 0;
};

std::string codepoint_to_utf8(unsigned int cp) {
  std::string out;
  if (cp <= 0x7F) {
    out.push_back(static_cast<char>(cp));
  } else if (cp <= 0x7FF) {
    out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  } else if (cp <= 0xFFFF) {
    out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  } else if (cp <= 0x10FFFF) {
    out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  }
  return out;
}

void setup_input_callbacks(GLFWwindow* win) {
  glfwSetCharCallback(win, [](GLFWwindow* w, unsigned int codepoint) {
    auto* context = static_cast<AppContext*>(glfwGetWindowUserPointer(w));
    if (!context || !context->pty) return;
    context->pty->write_input(codepoint_to_utf8(codepoint));
  });

  glfwSetKeyCallback(win, [](GLFWwindow* w, int key, int scancode, int action,
                             int mods) {
    (void)scancode;
    if (action != GLFW_PRESS && action != GLFW_REPEAT) return;

    auto* context = static_cast<AppContext*>(glfwGetWindowUserPointer(w));
    if (!context || !context->pty) return;
    auto* p = context->pty;

    if ((mods & GLFW_MOD_SHIFT) &&
        (key == GLFW_KEY_PAGE_UP || key == GLFW_KEY_PAGE_DOWN)) {
      const std::size_t max_offset = p->screen().scrollback_rows().size();
      const std::size_t page_size = p->screen().height();
      context->scrollback_offset =
          std::min(context->scrollback_offset, max_offset);
      if (key == GLFW_KEY_PAGE_UP) {
        context->scrollback_offset +=
            std::min(page_size, max_offset - context->scrollback_offset);
      } else {
        context->scrollback_offset =
            context->scrollback_offset > page_size
                ? context->scrollback_offset - page_size
                : 0;
      }
      context->needs_redraw = true;
      return;
    }

    if ((mods & GLFW_MOD_CONTROL) && key >= GLFW_KEY_A && key <= GLFW_KEY_Z) {
      char ctrl_char = static_cast<char>(key - GLFW_KEY_A + 1);
      p->write_input(&ctrl_char, 1);
      return;
    }

    switch (key) {
      case GLFW_KEY_ENTER:
      case GLFW_KEY_KP_ENTER:
        p->write_input("\r", 1);
        break;
      case GLFW_KEY_BACKSPACE:
        p->write_input("\x7f", 1);
        break;
      case GLFW_KEY_TAB:
        p->write_input("\t", 1);
        break;
      case GLFW_KEY_ESCAPE:
        p->write_input("\x1b", 1);
        break;
      case GLFW_KEY_UP:
        p->write_input("\x1b[A", 3);
        break;
      case GLFW_KEY_DOWN:
        p->write_input("\x1b[B", 3);
        break;
      case GLFW_KEY_RIGHT:
        p->write_input("\x1b[C", 3);
        break;
      case GLFW_KEY_LEFT:
        p->write_input("\x1b[D", 3);
        break;
      case GLFW_KEY_HOME:
        p->write_input("\x1b[H", 3);
        break;
      case GLFW_KEY_END:
        p->write_input("\x1b[F", 3);
        break;
      case GLFW_KEY_DELETE:
        p->write_input("\x1b[3~", 4);
        break;
      case GLFW_KEY_PAGE_UP:
        p->write_input("\x1b[5~", 4);
        break;
      case GLFW_KEY_PAGE_DOWN:
        p->write_input("\x1b[6~", 4);
        break;
      default:
        break;
    }
  });
}

}  // namespace

int main() {
#ifdef ENABLE_DEBUG
  sandpiper::support::log.set_logging_level(
      sandpiper::support::logger::type::debug);
#else
  sandpiper::support::log.activate_debug_print(false);
  sandpiper::support::log.set_logging_level(
      sandpiper::support::logger::type::info);
  sandpiper::support::log.activate_debug_file(true);
#endif
  sandpiper::support::log.info << "start" << std::endl;
  sandpiper::ui::Render render;
  sandpiper::ui::window.open_window();
  int fb_width = 0, fb_height = 0;
  glfwGetFramebufferSize(sandpiper::ui::window.window(), &fb_width, &fb_height);
  render.setup(FONT_PATH, 16, fb_width, fb_height);

  uint16_t cols = std::max(1, fb_width / static_cast<int>(render.cell_width()));
  uint16_t rows =
      std::max(1, fb_height / static_cast<int>(render.cell_height()));

  sandpiper::pty::pty pty(cols, rows);
  pty.open();
  glfwSwapInterval(1);
  setup_input_callbacks(sandpiper::ui::window.window());

  AppContext ctx{&render, &pty, true};
  glfwSetWindowUserPointer(sandpiper::ui::window.window(), &ctx);

  glfwSetFramebufferSizeCallback(
      sandpiper::ui::window.window(), [](GLFWwindow* w, int width, int height) {
        if (width <= 0 || height <= 0) return;

        auto* c = static_cast<AppContext*>(glfwGetWindowUserPointer(w));
        if (!c) return;

        if (c->render->resize(static_cast<uint16_t>(width),
                              static_cast<uint16_t>(height),
                              c->pty->screen())) {
          uint16_t new_cols = static_cast<uint16_t>(
              std::max(1, width / static_cast<int>(c->render->cell_width())));
          uint16_t new_rows = static_cast<uint16_t>(
              std::max(1, height / static_cast<int>(c->render->cell_height())));
          c->pty->resize(new_cols, new_rows);
        }

        c->needs_redraw = true;
      });

  glfwSetWindowRefreshCallback(
      sandpiper::ui::window.window(), [](GLFWwindow* w) {
        if (auto* c = static_cast<AppContext*>(glfwGetWindowUserPointer(w))) {
          c->needs_redraw = true;
        }
      });

  glfwSetScrollCallback(sandpiper::ui::window.window(), [](GLFWwindow* w,
                                                           double xoffset,
                                                           double yoffset) {
    (void)xoffset;
    auto* c = static_cast<AppContext*>(glfwGetWindowUserPointer(w));
    if (!c || !c->pty || yoffset == 0.0) return;

    const std::size_t max_offset = c->pty->screen().scrollback_rows().size();
    const std::size_t previous_offset = c->scrollback_offset;
    const std::size_t old_offset = std::min(previous_offset, max_offset);
    c->scrollback_offset = old_offset;
    if (yoffset > 0.0) {
      c->scrollback_offset = std::min(max_offset, old_offset + 3);
    } else {
      c->scrollback_offset = old_offset > 3 ? old_offset - 3 : 0;
    }
    c->needs_redraw |= c->scrollback_offset != previous_offset;
  });

  sandpiper::support::log.debug << "window open. size(" << fb_width << ", "
                                << fb_height << ") col:" << cols
                                << " rows:" << rows << std::endl;

  while (sandpiper::ui::window.running()) {
    glfwWaitEventsTimeout(0.016);

    bool has_data = false;
    if (!pty.poll_once(has_data)) {
      break;
    }
    if (has_data) {
      ctx.needs_redraw = true;
    }

    if (ctx.needs_redraw) {
      sandpiper::ui::window.begin_frame();
      render.render(pty.screen(), ctx.scrollback_offset);
#ifdef ENABLE_DEBUG
      pty.screen().dump_debug_json("/dev/shm/sandpiper_debug.json");
#endif
      sandpiper::ui::window.end_frame();
      ctx.needs_redraw = false;
    }
  }
  pty.close();
  sandpiper::ui::window.close_window();
  sandpiper::support::log.info << "close" << std::endl;
  return 0;
}
