```mermaid
flowchart LR
    subgraph src ["src"]
        src/main.cc["main.cc"]

        subgraph src/terminal ["src/terminal"]
            src/terminal/screen.h["screen.h"]
            src/terminal/screen.cc["screen.cc"]
            src/terminal/parser.h["parser.h"]
            src/terminal/parser.cc["parser.cc"]
        end

        subgraph src/pty ["src/pty"]
            src/pty/pty_session.h["pty_session.h"]
            src/pty/pty_session.cc["pty_session.cc"]
            src/pty/read_config.h["read_config.h"]
            src/pty/read_config.cc["read_config.cc"]
        end

        subgraph src/ui ["src/ui"]
            src/ui/font.h["font.h"]
            src/ui/font.cc["font.cc"]
            src/ui/render.h["render.h"]
            src/ui/render.cc["render.cc"]
            src/ui/window.h["window.h"]
            src/ui/window.cc["window.cc"]
        end
    end

    subgraph External ["External & System Headers"]
        poll.h["<poll.h>"]
        pty.h["<pty.h>"]
        sys/wait.h["<sys/wait.h>"]
        unistd.h["<unistd.h>"]
        glad/gl.h["<glad/gl.h>"]
        GLFW/glfw3.h["<GLFW/glfw3.h>"]
        ft2build.h["<ft2build.h>"]
    end

    %% Internal Dependencies
    src/terminal/screen.cc -.-> src/terminal/screen.h
    src/terminal/parser.cc -.-> src/terminal/parser.h
    src/terminal/parser.h --> src/terminal/screen.h

    src/main.cc --> src/pty/pty_session.h
    src/main.cc --> src/terminal/screen.h
    src/main.cc --> src/ui/render.h
    src/main.cc --> src/ui/window.h

    src/pty/pty_session.cc -.-> src/pty/pty_session.h
    src/pty/pty_session.cc --> src/terminal/parser.h
    src/pty/pty_session.cc --> src/terminal/screen.h
    src/pty/pty_session.h --> src/terminal/screen.h

    src/ui/render.cc -.-> src/ui/render.h
    src/ui/render.cc --> src/terminal/screen.h
    src/ui/render.h --> src/terminal/screen.h
    src/ui/window.cc -.-> src/ui/window.h

    %% External Dependencies
    src/pty/pty_session.cc --> poll.h
    src/pty/pty_session.cc --> pty.h
    src/pty/pty_session.cc --> sys/wait.h
    src/pty/pty_session.cc --> unistd.h
    src/pty/pty_session.h --> poll.h
    src/pty/pty_session.h --> sys/wait.h
    src/ui/render.cc --> glad/gl.h
    src/ui/render.cc --> GLFW/glfw3.h
    src/ui/render.cc --> ft2build.h
    src/ui/render.h --> glad/gl.h
    src/ui/render.h --> GLFW/glfw3.h
    src/ui/render.h --> ft2build.h
    src/ui/window.h --> glad/gl.h
    src/ui/window.h --> GLFW/glfw3.h
    src/ui/window.cc --> glad/gl
```
