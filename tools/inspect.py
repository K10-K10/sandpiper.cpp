#!/usr/bin/env python3
import json
import os
import re
import select
import sys
import termios
import time
import tty

JSON_PATH = "/dev/shm/sandpiper_debug.json"

FLAG_NAMES = [
    (1 << 0, "WIDE_CHAR"),
    (1 << 1, "WIDE_CHAR_SPACER"),
    (1 << 2, "BOLD"),
    (1 << 3, "FAINT"),
    (1 << 4, "ITALIC"),
    (1 << 5, "UNDERLINE"),
    (1 << 6, "SLOW_BLINK"),
    (1 << 7, "FAST_BLINK"),
    (1 << 8, "REVERSE"),
    (1 << 9, "STRIKETHROUGH"),
    (1 << 10, "WRAP"),
]

def decode_flags(flags: int) -> str:
    active = [name for bit, name in FLAG_NAMES if flags & bit]
    return " | ".join(active) if active else "NONE"

def unpack_rgb(val: int):
    r = (val >> 16) & 0xFF
    g = (val >> 8) & 0xFF
    b = val & 0xFF
    return r, g, b

def read_key_nonblocking() -> str:
    if not select.select([sys.stdin], [], [], 0)[0]:
        return ""
    ch = os.read(sys.stdin.fileno(), 1).decode("utf-8", errors="ignore")
    if ch == "\x1b":
        if select.select([sys.stdin], [], [], 0.005)[0]:
            rest = os.read(sys.stdin.fileno(), 32).decode("utf-8", errors="ignore")
            return ch + rest
    return ch

def render_snapshot(data: dict, ix: int, iy: int, follow: bool):
    w = data["width"]
    h = data["height"]
    cx = data["cursor_x"]
    cy = data["cursor_y"]
    cells = data["cells"]

    view_rows = min(h, 50)
    lines = ["\x1b[H"]
    mode_label = "FOLLOW" if follow else "MANUAL (hjkl / Arrows / Click)"
    lines.append(
        f"\x1b[1;36m[Sandpiper Inspector]\x1b[0m Grid:{w}x{h} "
        f"TermCur:({cx},{cy}) Inspect:({ix},{iy}) [{mode_label}] (f:follow, q:quit)\x1b[K\n"
    )

    for y in range(view_rows):
        row_wrap = "W" if (cells[y * w]["flags"] & (1 << 10)) else " "
        row_str = [f"{y:02d}[{row_wrap}] "]
        for x in range(w):
            cell = cells[y * w + x]
            cp = cell["c"]
            ch = chr(cp) if (32 <= cp <= 0x10FFFF and cp != 127) else " "
            fr, fg, fb = unpack_rgb(cell["fg"])
            br, bg, bb = unpack_rgb(cell["bg"])

            if x == ix and y == iy:
                row_str.append(f"\x1b[1;43;30m{ch}\x1b[0m")
            elif x == cx and y == cy:
                row_str.append(f"\x1b[46;30m{ch}\x1b[0m")
            else:
                row_str.append(f"\x1b[38;2;{fr};{fg};{fb};48;2;{br};{bg};{bb}m{ch}\x1b[0m")
        lines.append("".join(row_str) + "\x1b[K\n")

    lines.append("-" * 78 + "\x1b[K\n")
    for label, tx, ty in [("Inspect Cell", ix, iy), ("Term Cursor ", cx, cy)]:
        idx = ty * w + tx
        if 0 <= idx < len(cells):
            c = cells[idx]
            ch = chr(c["c"]) if c["c"] >= 32 else "NUL"
            fr, fg, fb = unpack_rgb(c["fg"])
            br, bg, bb = unpack_rgb(c["bg"])
            lines.append(
                f"{label} ({tx:2d},{ty:2d}) '{ch}' (U+{c['c']:04X}) | "
                f"FG:({fr:3d},{fg:3d},{fb:3d}) BG:({br:3d},{bg:3d},{bb:3d}) | "
                f"Flags: 0x{c['flags']:04X} [{decode_flags(c['flags'])}]\x1b[K\n"
            )

    lines.append("\x1b[J")
    sys.stdout.write("".join(lines))
    sys.stdout.flush()

def main():
    fd = sys.stdin.fileno()
    old_settings = termios.tcgetattr(fd)
    tty.setcbreak(fd)
    sys.stdout.write("\x1b[2J\x1b[?25l\x1b[?1000h\x1b[?1006h")
    sys.stdout.flush()

    last_mtime_ns = 0
    data = None
    ix, iy = 0, 0
    follow = True
    dirty = True

    try:
        while True:
            try:
                st = os.stat(JSON_PATH)
                if st.st_mtime_ns != last_mtime_ns:
                    last_mtime_ns = st.st_mtime_ns
                    with open(JSON_PATH, "r", encoding="utf-8") as f:
                        data = json.load(f)
                    if follow:
                        ix, iy = data["cursor_x"], data["cursor_y"]
                    else:
                        ix = min(ix, data["width"] - 1)
                        iy = min(iy, min(data["height"], 50) - 1)
                    dirty = True
            except (FileNotFoundError, json.JSONDecodeError):
                pass

            key = read_key_nonblocking()
            if key and data:
                w, h = data["width"], min(data["height"], 50)
                if key == "q":
                    break
                elif key == "f":
                    follow = not follow
                    if follow:
                        ix, iy = data["cursor_x"], data["cursor_y"]
                    dirty = True
                elif key in ("\x1b[A", "k"):
                    follow = False
                    iy = max(0, iy - 1)
                    dirty = True
                elif key in ("\x1b[B", "j"):
                    follow = False
                    iy = min(h - 1, iy + 1)
                    dirty = True
                elif key in ("\x1b[C", "l"):
                    follow = False
                    ix = min(w - 1, ix + 1)
                    dirty = True
                elif key in ("\x1b[D", "h"):
                    follow = False
                    ix = max(0, ix - 1)
                    dirty = True
                elif key.startswith("\x1b[<0;"):
                    m = re.match(r"\x1b\[<0;(\d+);(\d+)[Mm]", key)
                    if m:
                        term_col = int(m.group(1))
                        row = int(m.group(2)) - 2
                        col = term_col - 1 - len(f"{row:02d}[ ] ")
                        if 0 <= col < w and 0 <= row < h:
                            follow = False
                            ix, iy = col, row
                            dirty = True

            if dirty and data:
                render_snapshot(data, ix, iy, follow)
                dirty = False

            time.sleep(0.02)
    except KeyboardInterrupt:
        pass
    finally:
        termios.tcsetattr(fd, termios.TCSADRAIN, old_settings)
        sys.stdout.write("\x1b[?1000l\x1b[?1006l\x1b[?25h\n")
        sys.stdout.flush()

if __name__ == "__main__":
    main()
