#ifndef TYPERACER_CONSTANTS_HPP
#define TYPERACER_CONSTANTS_HPP

#include <string>
#include <vector>

namespace typeracer {
namespace constants {

// Terminal layout
constexpr int kMinTerminalWidth = 80;
constexpr int kMinTerminalHeight = 24;
constexpr int kTrackRightMargin = 5;
constexpr int kTrackLeftMargin = 2;
constexpr int kRaceTrackHeight = 7;  // 5 racers + borders

// Race configuration
constexpr int kTotalRacers = 5;
constexpr int kBotCount = 4;
constexpr int kMinSentencesPerRace = 2;
constexpr int kMaxSentencesPerRace = 3;

// Bot speed bounds (characters per minute)
constexpr double kMinBotCPM = 150.0;
constexpr double kMaxBotCPM = 400.0;

// Timing
constexpr int kCountdownStart = 5;
constexpr int kCountdownIntervalMs = 1000;
constexpr int kRaceUpdateIntervalMs = 50;
constexpr int kInputPollIntervalMs = 10;

// Stats display
constexpr int kStatsPerPage = 7;

// Paths
const std::string kConfigDir = "~/.config/typeracer/";
const std::string kSettingsFile = "settings.json";
const std::string kStatsFile = "stats.json";
const std::string kLanguagesConfigPath = "config/languages/";
const std::string kLanguagesResourcePath = "resources/languages/";

// Default settings
const std::string kDefaultLanguage = "english";
const std::string kDefaultCarEmoji = "\xF0\x9F\x9A\x97";  // Red car emoji

// Available vehicle emojis
const std::vector<std::string> kCarEmojis = {
    "\xF0\x9F\x9A\x97",              // 🚗 Red car
    "\xF0\x9F\x9A\x95",              // 🚕 Taxi
    "\xF0\x9F\x9A\x99",              // 🚙 Blue car
    "\xF0\x9F\x9A\x93",              // 🚓 Police car
    "\xF0\x9F\x9A\x91",              // 🚑 Ambulance
    "\xF0\x9F\x9A\x92",              // 🚒 Fire truck
    "\xF0\x9F\x9A\x8C",              // 🚌 Bus
    "\xF0\x9F\x9A\x8E",              // 🚎 Trolleybus
    "\xF0\x9F\x9A\x90",              // 🚐 Minibus
    "\xF0\x9F\x9A\x9A",              // 🚚 Truck
    "\xF0\x9F\x9A\x9B",              // 🚛 Articulated lorry
    "\xF0\x9F\x9A\x9C",              // 🚜 Tractor
    "\xF0\x9F\x9B\xBB",              // 🛻 Pickup truck
    "\xF0\x9F\x9B\xBA",              // 🛺 Auto rickshaw
    "\xF0\x9F\x8F\x8E\xEF\xB8\x8F",  // 🏎️ Racing car
    "\xF0\x9F\x9A\xB2",              // 🚲 Bicycle
    "\xF0\x9F\x9B\xB4",              // 🛴 Kick scooter
    "\xF0\x9F\x9B\xB5",              // 🛵 Motor scooter
    "\xF0\x9F\x8F\x8D\xEF\xB8\x8F",  // 🏍️ Motorcycle
    "\xF0\x9F\xA6\xBC",              // 🦼 Motorized wheelchair
    "\xF0\x9F\xA6\xBD",              // 🦽 Manual wheelchair
    "\xF0\x9F\x9A\x8B",              // 🚋 Tram car
    "\xF0\x9F\x9A\x81",              // 🚁 Helicopter
    "\xF0\x9F\x9B\xB8",              // 🛸 UFO
    "\xF0\x9F\x9B\xB6",              // 🛶 Canoe
    "\xF0\x9F\x9A\xA4",              // 🚤 Speedboat
    "\xE2\x9B\xB5",                  // ⛵ Sailboat
    "\xF0\x9F\x9B\xA5\xEF\xB8\x8F"   // 🛥️ Motor boat
};

// Bot names
const std::vector<std::string> kBotNames = {
    "Alex", "Jordan", "Casey", "Morgan", "Riley",
    "Taylor", "Quinn", "Avery", "Blake", "Drew",
    "Finn", "Harper", "Jade", "Kai", "Logan",
    "Nico", "Parker", "Reese", "Sage", "Tyler"
};

// Color pairs for ncurses
constexpr int kColorDefault = 1;
constexpr int kColorError = 2;
constexpr int kColorSuccess = 3;
constexpr int kColorHighlight = 4;
constexpr int kColorCountdown = 5;
constexpr int kColorTrackGreen = 6;
constexpr int kColorDimmed = 7;

// Key bindings
constexpr int kKeyNewRace = 'n';
constexpr int kKeyQuit = 'q';
constexpr int kKeyBack = 27;  // ESC
constexpr int kKeyPause = ' ';  // Space for replay pause/play

}  // namespace constants
}  // namespace typeracer

#endif  // TYPERACER_CONSTANTS_HPP
