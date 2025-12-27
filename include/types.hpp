#ifndef TYPERACER_TYPES_HPP
#define TYPERACER_TYPES_HPP

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

namespace typeracer {

// Forward declarations
class GameState;

// Game mode enumeration
enum class GameMode {
    kBasic,
    kAdvanced
};

// Race status
enum class RaceStatus {
    kCountdown,
    kRacing,
    kFinished
};

// Racer information
struct Racer {
    std::string name;
    std::string emoji;
    double progress;  // 0.0 to 1.0
    double speed;     // CPM or WPM depending on language
    int position;     // Finish position (0 if not finished)
    bool is_player;
    bool finished;
};

// Keystroke record for replay
struct KeystrokeRecord {
    char32_t character;
    int64_t timestamp_ms;  // Milliseconds from race start
    bool was_correct;
};

// Race result for stats
struct RaceResult {
    std::string id;
    std::string language;
    GameMode mode;
    std::string date_time;
    int64_t timestamp;  // Unix timestamp for sorting
    double speed;       // WPM or CPM
    double accuracy;    // Percentage
    int total_chars;
    int correct_chars;
    int64_t duration_ms;
    std::vector<std::string> misspelled_words;
    std::vector<KeystrokeRecord> keystrokes;
    std::string race_text;
    int finish_position;
};

// User settings
struct UserSettings {
    std::string language;
    std::string car_emoji;
};

// Menu options
enum class MenuOption {
    kBasicRace,
    kAdvancedRace,
    kSettings,
    kStats,
    kQuit
};

// Stats view options
enum class StatsViewOption {
    kAverageStats,
    kRaceHistory
};

// Direction for text rendering
enum class TextDirection {
    kLeftToRight,
    kRightToLeft
};

// Speed metric type
enum class SpeedMetric {
    kWPM,  // Words per minute
    kCPM   // Characters per minute
};

}  // namespace typeracer

#endif  // TYPERACER_TYPES_HPP
