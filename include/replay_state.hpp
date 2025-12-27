#ifndef TYPERACER_REPLAY_STATE_HPP
#define TYPERACER_REPLAY_STATE_HPP

#include <chrono>
#include <string>

#include "game_state.hpp"
#include "types.hpp"

namespace typeracer {

class ReplayState : public GameState {
 public:
    ReplayState(Game* game, const RaceResult& race_result);
    ~ReplayState() override = default;

    void OnEnter() override;
    void OnExit() override;
    bool HandleInput(int ch) override;
    void Update() override;
    void Render() override;

 private:
    void TogglePlayPause();
    void Reset();

    RaceResult race_result_;

    // Playback state
    bool is_playing_;
    std::chrono::steady_clock::time_point playback_start_;
    std::chrono::steady_clock::time_point pause_start_;
    int64_t paused_duration_ms_;
    size_t current_keystroke_index_;

    // Display state
    std::string displayed_text_;
    std::u32string target_u32_;
};

}  // namespace typeracer

#endif  // TYPERACER_REPLAY_STATE_HPP
