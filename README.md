# TypeRacer Terminal

A typing race game that runs in your terminal. Race against bots, track your stats, and improve your typing speed.

#### Languages currently supported:
- English
- Arabic

<img src="game.png" alt="Terminal typing game with emoji vehicles racing to a checkered flag finish line" width="700" />

## Features

- Race against 4 AI bots with varying speeds
- 28 vehicle emojis to choose from
- Checkered flag finish line
- Basic and Advanced modes (with/without diacritics)
- Persistent stats and race history
- Replay your races
- Arabic (RTL) and English support

## Who Is This For?

**If YOU:**

- ...want a distraction-free, terminal-based experience
- ...want to learn a new keyboard layout
- ...are a developer or command-line user

**Not for YOU if:**

- ...you need a GUI or mouse support
- ...you want to play multiplayer over a network
- ...you want advanced typing analytics or lessons

## Quick Start

### macOS
```bash
brew install cmake ncurses
```

### Linux (Ubuntu/Debian)
```bash
sudo apt-get install cmake libncurses5-dev libncursesw5-dev
```

### Build & Run 
```bash
# Build
mkdir build && cd build
cmake ..
make

# Run
./typeracer
```

**Requirements:** C++17 compiler, ncurses, CMake 3.14+

## Controls

| Key | Action |
|-----|--------|
| Arrow keys | Navigate menus |
| Enter | Select |
| ESC | Go back / Exit race |
| n | New race (after finishing) |
| q | Quit |

## Terminal Size

Minimum: 80x24 characters. The game will warn you if your terminal is too small.

## Settings

Your settings and stats are saved to `~/.config/typeracer/`:
- `settings.json` - Language and vehicle preferences
- `stats.json` - Race history

## License

MIT
