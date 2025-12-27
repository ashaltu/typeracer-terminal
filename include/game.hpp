#ifndef TYPERACER_GAME_HPP
#define TYPERACER_GAME_HPP

#include <memory>
#include <ncurses.h>
#include <string>

#include "game_state.hpp"
#include "language_adapter.hpp"
#include "settings_manager.hpp"
#include "stats_manager.hpp"
#include "types.hpp"

namespace typeracer {

class Game {
 public:
    Game();
    ~Game();

    // Main game loop
    void Run();

    // State management
    void ChangeState(std::unique_ptr<GameState> new_state);
    void PushState(std::unique_ptr<GameState> state);
    void PopState();

    // Request to quit the game
    void RequestQuit();

    // Get managers
    SettingsManager& GetSettingsManager() { return settings_manager_; }
    StatsManager& GetStatsManager() { return stats_manager_; }

    // Get current language adapter
    LanguageAdapter* GetLanguageAdapter() { return language_adapter_.get(); }

    // Set language (creates new adapter)
    void SetLanguage(const std::string& language_code);

    // Get terminal dimensions
    int GetTerminalWidth() const { return terminal_width_; }
    int GetTerminalHeight() const { return terminal_height_; }

    // UI helper methods
    void DrawBox(int y, int x, int height, int width, bool highlighted = false);
    void DrawCenteredText(int y, const std::string& text, int attr = A_NORMAL);
    void ClearScreen();

 private:
    // Initialize ncurses
    void InitNcurses();

    // Cleanup ncurses
    void CleanupNcurses();

    // Initialize colors
    void InitColors();

    // Update terminal dimensions
    void UpdateTerminalSize();

    // Check if terminal is large enough
    bool IsTerminalSizeValid() const;

    // Draw size warning
    void DrawSizeWarning();

    std::unique_ptr<GameState> current_state_;
    std::unique_ptr<GameState> next_state_;

    SettingsManager settings_manager_;
    StatsManager stats_manager_;
    std::unique_ptr<LanguageAdapter> language_adapter_;

    int terminal_width_;
    int terminal_height_;

    bool running_;
    bool ncurses_initialized_;
};

}  // namespace typeracer

#endif  // TYPERACER_GAME_HPP
