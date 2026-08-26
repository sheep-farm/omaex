# Omaex

A dead-simple command runner built with Qt Quick and C++.

Launch `omaex` and a small centered rectangle appears. Type any shell command, press `Enter`, and it runs — no terminal needed.

On Omarchy/Hyprland, add the rules from `config/hypr/omaex.lua` so the window floats, opens centered, and has a dedicated keybinding, just like `omacalc`:

```lua
o.window("omaex", { float = true, center = true, size = { 780, 180 } })
o.bind("SUPER + X", "Omaex", "omaex")
```

## Shortcuts

Drop shell scripts in `~/.config/omaex/shortcuts/` (created automatically on first run) and call them from the input box with `@name`:

```bash
# ~/.config/omaex/shortcuts/meucomando.sh
#!/bin/sh
echo "hello, $1"
```

Typing `@meucomando world` runs `meucomando.sh` with `world` as its argument. If no shortcut with that name exists, Omaex sends a desktop notification instead of running anything.

As you type a shortcut's name, the rest of it appears faded right after the cursor — inline autocomplete, like a browser's address bar. Press `Tab` (or `→` at the end of the text) to accept it, leaving the cursor ready for arguments.

## Configuration

Omaex saves its window geometry to `~/.config/Omacom/omaex.conf`:

```ini
[window]
geometry=@Rect(100 100 520 120)
x=100
y=100
width=520
height=120
maximized=false
```

Edit these values to control where and how large the window opens. When the window is closed normally, Omaex writes the current geometry back to the same file.

## Install

Clone the repository and run the included install script:

```bash
git clone https://github.com/sheep-farm/omaex.git
cd omaex
bin/install
```

This builds the project, copies the `omaex` binary to `~/.local/bin`, and adds the Omarchy/Hyprland window rule and `SUPER + X` keybinding so omaex launches floating and centered at 780 x 180 — the 520 x 120 design size scaled up 1.5x, so the interface grows without distorting.

To uninstall, run `bin/install uninstall`.

Alternatively, build locally with `bin/build` or install via the Omarchy Package Repository using the `omaex` package.

## Usage

```bash
omaex
```

Type a command in the centered input box and press `Enter` to execute it. Press `Esc` or `Ctrl+Q` to close without running anything.

## Requirements

- Qt 6: `qt6-base`, `qt6-declarative`
- `xdg-desktop-portal` and a portal backend

The iA Writer Mono font is bundled under the SIL Open Font License 1.1; see `fonts/OFL.txt`.
