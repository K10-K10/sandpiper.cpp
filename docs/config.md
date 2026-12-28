# Sandpiper Configuration

Sandpiper reads user settings from a plain key-value configuration file.
If the file does not exist or a key is omitted, built-in default values are used.

## File Location

```text
~/.config/sandpiper/config
```

## Syntax

- One setting per line in key = value format.
- Lines starting with # are treated as comments.
- Blank lines are ignored.
- Leading and trailing spaces around keys and values are trimmed.
- String values may optionally be wrapped in single (') or double (") quotes.

```toml
# Example configuration
font_path = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"
font_size = 16

window_width = 1000
window_height = 1000
window_title = "Sandpiper"

shell = "/bin/bash"
scrollback_lines = 10000

theme = ""
```

## Available Options

|Key|Type|Default|Description
|---|----|-------|-----------
|font_path|string|/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf|Path to the primary font file (.ttf / .otf). |
|font_size|int|16|Font size in pixels.|
|window_width|int|1000|Initial window width in pixels.|
|window_height|int|1000|Initial window height in pixels.|
|window_title|string|Sandpiper|Initial window title.|
|shell|string|/bin/bash|Path to the shell executable (empty uses system default).|
|scrollback_lines|int|10000|Maximum number of lines kept in scrollback history.|
|theme|string||Color theme name.|

## Example

```text
font_path = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"
font_size = 16
window_width = 1200
window_height = 800
```
