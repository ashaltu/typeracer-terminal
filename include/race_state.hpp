#ifndef TYPERACER_RACE_STATE_HPP
#define TYPERACER_RACE_STATE_HPP

#include <chrono>
#include <memory>
#include <vector>

#include "bot.hpp"
#include "game_state.hpp"
#include "input_field.hpp"
#include "race_recorder.hpp"
#include "race_track.hpp"
#include "types.hpp"

namespace typeracer {

class RaceState : public GameState {
 public:
    RaceState(Game* game, GameMode mode);
    ~RaceState() override = default;

    void OnEnter() override;
    void OnExit() override;
    bool HandleInput(int ch) override;
    void Update() override;
    void Render() override;

 private:
    // Initialize race data
    void InitializeRace();

    // Initialize bots with random names and emojis
    void InitializeBots();

    // Generate race text from sentences
    void GenerateRaceText();

    // Start the countdown
    void StartCountdown();

    // Start the actual race
    void StartRace();

    // Update countdown
    void UpdateCountdown();

    // Update race progress
    void UpdateRace();

    // Check for race completion
    void CheckRaceCompletion();

    // Assign finish positions
    void AssignPositions();

    // Save race results
    void SaveResults();

    // Build racer list for track display
    std::vector<Racer> BuildRacerList() const;

    // Render countdown overlay
    void RenderCountdown();

    // Render race completed UI
    void RenderRaceComplete();

    // Convert ncurses input to UTF-32 character
    char32_t ConvertInputToChar(int ch);

    GameMode mode_;
    RaceStatus status_;

    std::string race_text_;
    int total_characters_;

    // Player state
    std::string player_emoji_;
    double player_progress_;
    double player_speed_;
    int player_position_;
    bool player_finished_;

    // Bots
    std::vector<std::unique_ptr<Bot>> bots_;

    // Position tracking
    int next_position_;

    // UI components
    RaceTrack race_track_;
    InputField input_field_;
    RaceRecorder recorder_;

    // Timing
    std::chrono::steady_clock::time_point countdown_start_;
    std::chrono::steady_clock::time_point race_start_;
    int countdown_value_;

    // Race result for stats
    RaceResult result_;

    // Multi-byte input buffer for UTF-8
    std::string input_buffer_;
    int expected_continuation_bytes_;
};

}  // namespace typeracer

#endif  // TYPERACER_RACE_STATE_HPP
