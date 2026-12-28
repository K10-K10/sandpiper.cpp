# Architecture

Sandpiper is divided into application-loop, PTY, terminal, and UI components.

```mermaid
flowchart LR
    shell[Shell process]
    pty[PTY master / pty_session]
    parser[VT/ANSI parser]
    screen[Screen grid and scrollback]
    window[GLFW window and input]
    render[OpenGL renderer]
    freetype[FreeType glyph cache]

    shell <-->|PTY bytes| pty
    pty --> parser
    parser --> screen
    window -->|keyboard and mouse| pty
    screen --> render
    freetype --> render
    render --> window
```

## Components

### Application loop

[`src/main.cc`](../src/main.cc) creates the window and renderer, opens the PTY,
dispatches GLFW input callbacks, polls terminal output, and redraws only when
a redraw is needed.

### PTY

[`src/pty/pty_session.cc`](../src/pty/pty_session.cc) creates a POSIX
pseudo-terminal, starts the shell, polls for output, forwards keyboard input,
and updates the terminal size.

### Terminal parser

[`src/terminal/parser.cc`](../src/terminal/parser.cc) decodes UTF-8 and
recognizes control sequences. Supported state changes update
[`src/terminal/screen.cc`](../src/terminal/screen.cc), including cursor
movement, erase operations, scrolling, alternate-screen operations, and text
attributes.

### Screen model

[`src/terminal/screen.h`](../src/terminal/screen.h) stores a flat grid of
`Cell` values. Each cell contains a code point, foreground and background
colors, and style flags. Rows removed from the active grid are retained in a
bounded scrollback deque.

### Window and renderer

[`src/ui/window.cc`](../src/ui/window.cc) owns the GLFW window and OpenGL
context. [`src/ui/render.cc`](../src/ui/render.cc) loads glyph textures with
FreeType and batches background and text geometry by color or texture for
each frame.
