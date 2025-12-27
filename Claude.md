# TypeRacer Terminal Game - Design Document

## Overview

A terminal-based typing race game supporting multiple languages (initially Arabic and English) with bot opponents, persistent stats, and replay functionality. Built in C++17 using ncurses for terminal UI.

## Architecture

### Core Design Pattern: Language Adapter

The central architectural decision is the **Adapter Pattern** for language support. Each language is defined by:

1. **JSON Configuration** (`config/languages/{lang}.json`):
   - Language metadata (name, code, direction RTL/LTR)
   - Speed metric (WPM for English, CPM for Arabic)
   - Diacritics handling (basic mode strips diacritics, advanced keeps them)
   - Character set validation rules

2. **Resource Files** (`resources/languages/{lang}/`):
   - `basic.json` - Simple sentences without diacritics
   - `advanced.json` - Complex sentences with full diacritics

3. **LanguageAdapter Interface**:
   - `getText(mode)` - Retrieves race sentences
   - `calculateSpeed(chars, time)` - Computes WPM or CPM
   - `getSpeedUnit()` - Returns display unit string
   - `isRTL()` - Text direction for rendering
   - `stripDiacritics(text)` - For basic mode processing
   - `validateChar(expected, typed)` - Character matching logic

Adding a new language requires only: creating JSON config, adding sentence resources, and no code changes.

## Component Structure

### Game States (State Machine)
- **MenuState**: Main menu navigation
- **RaceState**: Active typing race with bots
- **StatsState**: Historical stats viewer with pagination
- **SettingsState**: Persistent configuration editor
- **ReplayState**: Playback of recorded races

### Core Classes

- **Game**: Main loop, state management, ncurses lifecycle
- **RaceTrack**: Renders vehicles (emojis), handles RTL/LTR positioning
- **InputField**: Text entry with error highlighting (red for mistakes)
- **Bot**: Simulated racer with randomized speed within bounds
- **RaceRecorder**: Captures keystroke timing for replay
- **StatsManager**: Persistence via JSON in `~/.config/typeracer/`
- **SettingsManager**: User preferences persistence

### Data Flow

```
User Input -> InputField -> RaceState -> Update player position
                                      -> Check completion
                                      -> Record keystroke timing
Bot Timer  -> Bot[] -> RaceState -> Update bot positions
RaceState  -> RaceTrack -> Render all vehicles
```

## Key Implementation Details

### Race Visualization
- Vehicles move **right-to-left** across full terminal width (minus threshold buffer)
- Each vehicle: `[emoji] [NAME]` where NAME is "YOU" for player, random for bots
- Finish position shows WPM/CPM during race, then place ("1st place!") on completion
- Race track container turns green during countdown completion

### Error Handling
- On incorrect character: input blocked until correct character typed
- All subsequent text highlighted red regardless of partial correctness
- Word marked as misspelled if any character was wrong

### Countdown Sequence
- 5, 4, 3, 2, 1, GO! with visual countdown in race area
- Race track box border turns green on "GO!"

### Replay System
- Records: character typed, timestamp (milliseconds from race start)
- Playback: renders character-by-character at exact recorded intervals
- Controls: play/pause toggle

### Persistence
- Location: `~/.config/typeracer/`
- `settings.json`: language, car emoji, user preferences
- `stats.json`: all race history, organized by date
- Stats include: speed, accuracy, misspelled words list, race duration

## Build System

CMake with the following dependencies:
- ncursesw (wide character support for Unicode/emojis)
- nlohmann/json (JSON parsing)

## Global Constants

Centralized in `include/constants.hpp`:
- MIN_TERMINAL_WIDTH, TRACK_RIGHT_MARGIN
- MIN_BOT_SPEED, MAX_BOT_SPEED
- SENTENCES_PER_RACE range
- STATS_PER_PAGE (7)
- Countdown duration, update intervals
