# Configuration

Sandpiper reads configuration from:

```text
~/.config/sandpiper/config
```

If the file does not exist or cannot be opened, Sandpiper uses the built-in
defaults.

## Syntax

Each setting is written as a key-value pair:

```text
key = value
```

Whitespace around the key and value is ignored. Keys and values may be
unquoted or surrounded by matching single or double quotes.

```text
font_path = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"
font_size = 16
window_width = 1000
window_height = 1000
```

> [!NOTE]
> The current parser does not treat lines beginning with `#` as comments.
> An empty key or value is ignored and produces a warning or debug log.

## Supported Options

| Key | Description | Built-in default |
| --- | --- | --- |
| `font_path` | Path to the font file loaded by FreeType | Empty |
| `font_size` | Font size in pixels | `16` |
| `window_width` | Window width setting in pixels; not yet applied to the GLFW window | `1000` |
| `window_height` | Window height setting in pixels; not yet applied to the GLFW window | `1000` |

Integer values are parsed with `std::stoi`. Invalid values leave the affected
setting at its previous value.

## Example

```text
font_path = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"
font_size = 16
window_width = 1200
window_height = 800
```
