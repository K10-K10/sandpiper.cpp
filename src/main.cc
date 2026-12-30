// copyright (c) 2026 K10-K10

#ifndef SANDPIPER_WITH_GRAPHICS
#define SANDPIPER_WITH_GRAPHICS
#endif

#include <algorithm>
#include <chrono>
#include <csignal>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "pty/pty_session.h"
#include "support/config.h"
#include "support/logger/logger.h"
#include "support/version.h"
#include "ui/popup.h"
#include "ui/render.h"
#include "ui/window.h"

namespace {
struct AppContext {
  sandpiper::ui::Render* render;
  sandpiper::pty::pty* pty;
  bool needs_redraw = true;
  std::size_t scrollback_offset = 0;
  struct Point {
    std::size_t row = 0;
    uint16_t col = 0;
  };
  Point selection_anchor;
  Point selection_end;
  bool selecting = false;
  bool has_selection = false;
  sandpiper::ui::Popup* close_popup = nullptr;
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

AppContext::Point normalize_selection_point(AppContext& context, double mouse_x,
                                            double mouse_y,
                                            GLFWwindow* window) {
  int window_width = 1;
  int window_height = 1;
  int framebuffer_width = 1;
  int framebuffer_height = 1;
  glfwGetWindowSize(window, &window_width, &window_height);
  glfwGetFramebufferSize(window, &framebuffer_width, &framebuffer_height);
  if (window_width <= 0) { window_width = 1;
}
  if (window_height <= 0) { window_height = 1;
}

  const double fb_x =
      mouse_x * static_cast<double>(framebuffer_width) / window_width;
  const double fb_y =
      mouse_y * static_cast<double>(framebuffer_height) / window_height;

  const int cell_width =
      std::max(1, static_cast<int>(context.render->cell_width()));
  const int cell_height =
      std::max(1, static_cast<int>(context.render->cell_height()));
  const uint16_t col = static_cast<uint16_t>(
      std::clamp(static_cast<int>(fb_x / cell_width), 0,
                 static_cast<int>(context.pty->screen().width()) - 1));
  const uint16_t row = static_cast<uint16_t>(
      std::clamp(static_cast<int>(fb_y / cell_height), 0,
                 static_cast<int>(context.pty->screen().height()) - 1));

  const std::size_t scrollback_size =
      context.pty->screen().scrollback_rows().size();
  const std::size_t first_line =
      scrollback_size - std::min(context.scrollback_offset, scrollback_size);
  return {first_line + row, col};
}

bool selection_before(const AppContext::Point& lhs,
                      const AppContext::Point& rhs) {
  return lhs.row < rhs.row || (lhs.row == rhs.row && lhs.col < rhs.col);
}

std::string selected_text(AppContext& context) {
  if (!context.has_selection) { return {};
}

  AppContext::Point start = context.selection_anchor;
  AppContext::Point end = context.selection_end;
  if (selection_before(end, start)) { std::swap(start, end);
}

  const auto& screen = context.pty->screen();
  const auto& scrollback = screen.scrollback_rows();
  std::string out;

  for (std::size_t row = start.row; row <= end.row; ++row) {
    const sandpiper::terminal::Row* scrollback_row =
        row < scrollback.size() ? &scrollback[row] : nullptr;
    const std::vector<sandpiper::terminal::Cell>* cells = nullptr;
    if (scrollback_row != nullptr) {
      cells = &scrollback_row->row;
    } else {
      const std::size_t active_row = row - scrollback.size();
      if (active_row >= screen.height()) { break;
}
      cells = nullptr;
      // Active cells are handled directly below.
      (void)active_row;
    }

    const uint16_t row_start = row == start.row ? start.col : 0;
    const uint16_t row_end =
        row == end.row ? end.col : static_cast<uint16_t>(screen.width() - 1);

    for (uint16_t col = row_start; col <= row_end; ++col) {
      sandpiper::terminal::Cell cell;
      if (cells != nullptr) {
        if (col >= cells->size()) { break;
}
        cell = (*cells)[col];
      } else {
        const std::size_t active_row = row - scrollback.size();
        const std::size_t index =
            (active_row * screen.width()) + static_cast<std::size_t>(col);
        if (index >= screen.active_grid().size()) { break;
}
        cell = screen.active_grid()[index];
      }

      if (cell.has_flag(sandpiper::terminal::CellFlags::WIDE_CHAR_SPACER)) {
        continue;
      }
      if (cell.c == U'\0') {
        out.push_back(' ');
      } else {
        out += codepoint_to_utf8(cell.c);
      }
    }

    if (row != end.row) {
      bool wrapped = false;
      if (row + 1 >= scrollback.size()) {
        const std::size_t active_row = row + 1 - scrollback.size();
        if (active_row < screen.height()) {
          wrapped = screen.active_grid()[active_row * screen.width()].has_flag(
              sandpiper::terminal::CellFlags::WRAP);
        }
      }
      if (!wrapped) { out.push_back('\n');
}
    }
  }

  while (!out.empty() && (out.back() == '\n' || out.back() == ' ')) {
    out.pop_back();
  }
  return out;
}

void scroll_to_bottom(AppContext& context) {
  if (context.scrollback_offset == 0) { return;
}
  context.scrollback_offset = 0;
  context.needs_redraw = true;
}

void setup_input_callbacks(GLFWwindow* win) {
  glfwSetCharCallback(win, [](GLFWwindow* w, unsigned int codepoint) {
    auto* context = static_cast<AppContext*>(glfwGetWindowUserPointer(w));
    if (!context || !context->pty) { return;
}
    scroll_to_bottom(*context);
    context->pty->write_input(codepoint_to_utf8(codepoint));
  });

  glfwSetKeyCallback(win, [](GLFWwindow* w, int key, int scancode, int action,
                             int mods) {
    (void)scancode;
    if (action != GLFW_PRESS && action != GLFW_REPEAT) { return;
}

    auto* context = static_cast<AppContext*>(glfwGetWindowUserPointer(w));
    if (!context || !context->pty) { return;
}
    auto* p = context->pty;

    if (mods & GLFW_MOD_CONTROL) {
      // Ctrl
      if (key == GLFW_KEY_C) {
        if ((mods & GLFW_MOD_SHIFT) && context->has_selection) {
          const std::string text = selected_text(*context);
          glfwSetClipboardString(w, text.c_str());
        } else {
          scroll_to_bottom(*context);
          char ctrl_char = '\x03';
          p->write_input(&ctrl_char, 1);
        }
        return;
      }
      if (key == GLFW_KEY_V) {
        if (const char* text = glfwGetClipboardString(w); text != nullptr) {
          scroll_to_bottom(*context);
          p->write_input(text, std::char_traits<char>::length(text));
        }
        return;
      }
    }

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

void windowCloseCallback(GLFWwindow* window) {
  auto* context = static_cast<AppContext*>(glfwGetWindowUserPointer(window));
  if ((context == nullptr) || (context->pty == nullptr)) {
    sandpiper::support::log.error
        << "Cannot handle window close without an application context."
        << '\n';
    glfwSetWindowShouldClose(window, GLFW_FALSE);
    return;
  }

  if (!context->pty->procsss_running()) { return;
}

  glfwSetWindowShouldClose(window, GLFW_FALSE);
  if ((context->close_popup == nullptr) || !context->close_popup->open()) {
    sandpiper::support::log.error
        << "Failed to open the child-process confirmation popup." << '\n';
  }
}

}  // namespace

int main() {
  try {
    const auto initialization_start = std::chrono::steady_clock::now();
#ifdef ENABLE_DEBUG
    sandpiper::support::log.set_print_logging_level(
        sandpiper::support::logger::type::debug);
    sandpiper::support::log.set_file_logging_level(
        sandpiper::support::logger::type::info);
#else
    sandpiper::support::log.activate_debug_print(false);
    sandpiper::support::log.set_file_logging_level(
        sandpiper::support::logger::type::info);
    sandpiper::support::log.activate_debug_file(true);
#endif
    sandpiper::support::log.info << "start" << '\n';
    sandpiper::ui::Render render;
    sandpiper::ui::window.open_window();
    sandpiper::config::Config config = sandpiper::config::load();
    int fb_width = 0;
    int fb_height = 0;
    glfwGetFramebufferSize(sandpiper::ui::window.window(), &fb_width,
                           &fb_height);
    render.setup(config.font.path, config.font.size, fb_width, fb_height);

    setenv("SANDPIPER_GLFW_VERSION", std::string(GLFW_VERSION_STRING).c_str(),
           1);
    setenv("SANDPIPER_OPENGL_VERSION", std::string(OPENGL_VERSION).c_str(), 1);

    uint16_t cols =
        std::max(1, fb_width / static_cast<int>(render.cell_width()));
    uint16_t rows =
        std::max(1, fb_height / static_cast<int>(render.cell_height()));

    sandpiper::pty::pty pty(cols, rows);
    pty.open();
    glfwSwapInterval(1);
    setup_input_callbacks(sandpiper::ui::window.window());

    AppContext ctx{&render, &pty, true};
    glfwSetWindowUserPointer(sandpiper::ui::window.window(), &ctx);

    glfwSetMouseButtonCallback(
        sandpiper::ui::window.window(),
        [](GLFWwindow* w, int button, int action, int mods) {
          (void)mods;
          if (button != GLFW_MOUSE_BUTTON_LEFT) { return;
}
          auto* c = static_cast<AppContext*>(glfwGetWindowUserPointer(w));
          if (!c) { return;
}

          if (action == GLFW_PRESS) {
            double x = 0.0;
            double y = 0.0;
            glfwGetCursorPos(w, &x, &y);
            c->selection_anchor = normalize_selection_point(*c, x, y, w);
            c->selection_end = c->selection_anchor;
            c->selecting = true;
            c->has_selection = false;
            c->needs_redraw = true;
          } else if (action == GLFW_RELEASE) {
            c->selecting = false;
            c->has_selection =
                c->selection_anchor.row != c->selection_end.row ||
                c->selection_anchor.col != c->selection_end.col;
            c->needs_redraw = true;
          }
        });

    glfwSetCursorPosCallback(
        sandpiper::ui::window.window(), [](GLFWwindow* w, double x, double y) {
          auto* c = static_cast<AppContext*>(glfwGetWindowUserPointer(w));
          if (!c || !c->selecting) { return;
}
          c->selection_end = normalize_selection_point(*c, x, y, w);
          c->has_selection = c->selection_anchor.row != c->selection_end.row ||
                             c->selection_anchor.col != c->selection_end.col;
          c->needs_redraw = true;
        });

    glfwSetFramebufferSizeCallback(
        sandpiper::ui::window.window(),
        [](GLFWwindow* w, int width, int height) {
          if (width <= 0 || height <= 0) { return;
}

          auto* c = static_cast<AppContext*>(glfwGetWindowUserPointer(w));
          if (!c) { return;
}

          if (c->render->resize(static_cast<uint16_t>(width),
                                static_cast<uint16_t>(height),
                                c->pty->screen())) {
            uint16_t new_cols = static_cast<uint16_t>(
                std::max(1, width / static_cast<int>(c->render->cell_width())));
            uint16_t new_rows = static_cast<uint16_t>(std::max(
                1, height / static_cast<int>(c->render->cell_height())));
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
    glfwSetWindowCloseCallback(sandpiper::ui::window.window(),
                               windowCloseCallback);
    glfwSetScrollCallback(sandpiper::ui::window.window(), [](GLFWwindow* w,
                                                             double xoffset,
                                                             double yoffset) {
      (void)xoffset;
      auto* c = static_cast<AppContext*>(glfwGetWindowUserPointer(w));
      if (!c || !c->pty || yoffset == 0.0) { return;
}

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

    sandpiper::ui::Popup close_popup(sandpiper::ui::window.window(), config,
                                     "Close window?",
                                     "Child processes will be terminated.");
    ctx.close_popup = &close_popup;

    sandpiper::support::log.debug << "window open. size(" << fb_width << ", "
                                  << fb_height << ") col:" << cols
                                  << " rows:" << rows << '\n';
    const auto initialization_elapsed =
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - initialization_start);
    sandpiper::support::log.info
        << "Initialization elapsed_us=" << initialization_elapsed.count()
        << '\n';

    const auto redraw_minimum_interval =
        std::chrono::duration<double>(1.0 / 60.0);
    auto last_render_time = std::chrono::steady_clock::time_point::min();
    constexpr std::size_t max_pty_reads_per_cycle = 32;
    while (sandpiper::ui::window.running()) {
      glfwWaitEventsTimeout(0.016);
      bool has_data = false;
      bool pty_running = true;
      for (std::size_t read_count = 0; read_count < max_pty_reads_per_cycle;
           ++read_count) {
        bool chunk_has_data = false;
        if (!pty.poll_once(chunk_has_data)) {
          pty_running = false;
          break;
        }
        has_data |= chunk_has_data;
        if (!chunk_has_data) { break;
}
      }
      if (!pty_running) { break;
}
      if (has_data) {
        ctx.needs_redraw = true;
      }

      if (close_popup.is_open() && !close_popup.render_frame() &&
          close_popup.confirmed()) {
        glfwSetWindowShouldClose(sandpiper::ui::window.window(), GLFW_TRUE);
      }

      const auto now = std::chrono::steady_clock::now();
      if (ctx.needs_redraw &&
          (last_render_time == std::chrono::steady_clock::time_point::min() ||
           now - last_render_time >= redraw_minimum_interval)) {
        ctx.needs_redraw = false;
        last_render_time = now;
        sandpiper::ui::window.begin_frame();
        if (ctx.has_selection) {
          AppContext::Point start = ctx.selection_anchor;
          AppContext::Point end = ctx.selection_end;
          if (selection_before(end, start)) { std::swap(start, end);
}

          const std::size_t scrollback_size =
              pty.screen().scrollback_rows().size();
          const std::size_t first_line =
              scrollback_size -
              std::min(ctx.scrollback_offset, scrollback_size);
          const std::size_t last_line = first_line + pty.screen().height();

          if (start.row < last_line && end.row >= first_line) {
            const std::size_t viewport_start_row =
                start.row < first_line ? 0 : start.row - first_line;
            const std::size_t viewport_end_row = end.row >= last_line
                                                     ? pty.screen().height() - 1
                                                     : end.row - first_line;
            render.set_selection(
                viewport_start_row, start.row < first_line ? 0 : start.col,
                viewport_end_row,
                end.row >= last_line ? pty.screen().width() - 1 : end.col);
          } else {
            render.clear_selection();
          }
        } else {
          render.clear_selection();
        }
        render.render(pty.screen(), ctx.scrollback_offset);
#ifdef ENABLE_DEBUG
        pty.screen().dump_debug_json("/dev/shm/sandpiper_debug.json");
#endif
        sandpiper::ui::window.end_frame();
      }
    }
    sandpiper::support::log.info
        << "Performance summary: render_frames=" << render.get_frame_count()
        << ", render_avg_us=" << render.get_avg()
        << ", render_max_us=" << render.get_max_elapsed()
        << ", parser_feeds=" << pty.parser().get_feed_count()
        << ", parser_avg_us=" << pty.parser().get_avg()
        << ", parser_max_us=" << pty.parser().get_max_elapsed() << '\n';
    close_popup.close();
    pty.close();
    sandpiper::ui::window.close_window();
    const auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - initialization_start);
    sandpiper::support::log.info << "close total_us=" << elapsed.count()
                                 << '\n';
    return 0;
  } catch (const std::exception& e) {
    sandpiper::support::log.error << "Fatal error: " << e.what() << '\n';
    return 1;
  }
}
