#include "replay_state.hpp"

#include "constants.hpp"
#include "game.hpp"
#include "stats_state.hpp"
#include "utils.hpp"

namespace typeracer {

ReplayState::ReplayState(Game* game, const RaceResult& race_result)
    : GameState(game),
      race_result_(race_result),
      is_playing_(false),
      paused_duration_ms_(0),
      current_keystroke_index_(0) {}

void ReplayState::OnEnter() {
    Reset();
    target_u32_ = utils::Utf8ToUtf32(race_result_.race_text);
}

void ReplayState::OnExit() {
    // Nothing to clean up
}

void ReplayState::Reset() {
    is_playing_ = false;
    current_keystroke_index_ = 0;
    paused_duration_ms_ = 0;
    displayed_text_.clear();
}

void ReplayState::TogglePlayPause() {
    if (is_playing_) {
        // Pause
        is_playing_ = false;
        pause_start_ = std::chrono::steady_clock::now();
    } else {
        // Play or resume
        if (current_keystroke_index_ == 0 && displayed_text_.empty()) {
            // Start from beginning
            playback_start_ = std::chrono::steady_clock::now();
            paused_duration_ms_ = 0;
        } else if (pause_start_ != std::chrono::steady_clock::time_point{}) {
            // Resume from pause
            auto now = std::chrono::steady_clock::now();
            paused_duration_ms_ +=
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    now - pause_start_)
                    .count();
        }
        is_playing_ = true;
    }
}

bool ReplayState::HandleInput(int ch) {
    switch (ch) {
        case constants::kKeyPause:
            TogglePlayPause();
            return true;
        case 'r':
        case 'R':
            Reset();
            return true;
        case constants::kKeyBack:
        case 'q':
        case 'Q':
            game_->ChangeState(std::make_unique<StatsState>(game_));
            return true;
        default:
            return false;
    }
}

void ReplayState::Update() {
    if (!is_playing_ || race_result_.keystrokes.empty()) {
        return;
    }

    // Calculate current playback time
    auto now = std::chrono::steady_clock::now();
    int64_t elapsed_ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            now - playback_start_)
            .count() -
        paused_duration_ms_;

    // Process keystrokes up to current time
    while (current_keystroke_index_ < race_result_.keystrokes.size()) {
        const auto& keystroke =
            race_result_.keystrokes[current_keystroke_index_];

        if (keystroke.timestamp_ms <= elapsed_ms) {
            // Only add correct keystrokes to display
            if (keystroke.was_correct) {
                displayed_text_ += utils::Utf8CharToString(keystroke.character);
            }
            current_keystroke_index_++;
        } else {
            break;
        }
    }

    // Check if replay is complete
    if (current_keystroke_index_ >= race_result_.keystrokes.size()) {
        is_playing_ = false;
    }
}

void ReplayState::Render() {
    game_->ClearScreen();

    int width = game_->GetTerminalWidth();
    int height = game_->GetTerminalHeight();

    // Title
    game_->DrawCenteredText(2, "Race Replay", A_BOLD);

    // Race info
    std::string info = race_result_.date_time + " | " +
                       (race_result_.mode == GameMode::kBasic ? "Basic" : "Advanced") +
                       " | " + race_result_.language;
    game_->DrawCenteredText(4, info);

    // Progress bar
    int progress_y = 6;
    int progress_width = width - 10;
    int progress_x = 5;

    double progress = 0.0;
    if (!race_result_.keystrokes.empty()) {
        progress = static_cast<double>(current_keystroke_index_) /
                   race_result_.keystrokes.size();
    }

    int filled = static_cast<int>(progress * (progress_width - 2));

    mvaddch(progress_y, progress_x, '[');
    for (int i = 0; i < progress_width - 2; ++i) {
        if (i < filled) {
            attron(COLOR_PAIR(constants::kColorSuccess));
            mvaddch(progress_y, progress_x + 1 + i, '=');
            attroff(COLOR_PAIR(constants::kColorSuccess));
        } else {
            mvaddch(progress_y, progress_x + 1 + i, '-');
        }
    }
    mvaddch(progress_y, progress_x + progress_width - 1, ']');

    std::string progress_text =
        std::to_string(static_cast<int>(progress * 100)) + "%";
    mvprintw(progress_y, progress_x + progress_width + 1, "%s", progress_text.c_str());

    // Draw text display box
    int box_y = 8;
    int box_height = 6;
    int box_width = width - 4;
    int box_x = 2;

    game_->DrawBox(box_y, box_x, box_height, box_width);

    // Target text (dimmed)
    int text_y = box_y + 1;
    attron(COLOR_PAIR(constants::kColorDimmed));

    // Truncate if needed
    std::string target_display = race_result_.race_text;
    if (utils::GetDisplayWidth(target_display) > box_width - 4) {
        target_display = utils::Utf8Substr(target_display, 0, box_width - 7) + "...";
    }
    mvprintw(text_y, box_x + 2, "%s", target_display.c_str());
    attroff(COLOR_PAIR(constants::kColorDimmed));

    // Typed text (highlighted)
    int typed_y = box_y + 3;
    attron(COLOR_PAIR(constants::kColorSuccess));

    std::string typed_display = displayed_text_;
    if (utils::GetDisplayWidth(typed_display) > box_width - 4) {
        // Show last portion if too long
        size_t start = displayed_text_.length() > static_cast<size_t>(box_width - 7)
                           ? displayed_text_.length() - (box_width - 7)
                           : 0;
        typed_display = "..." + displayed_text_.substr(start);
    }
    mvprintw(typed_y, box_x + 2, "%s", typed_display.c_str());
    attroff(COLOR_PAIR(constants::kColorSuccess));

    // Playback status
    int status_y = box_y + box_height + 2;

    std::string status;
    if (current_keystroke_index_ >= race_result_.keystrokes.size()) {
        status = "[COMPLETE]";
        attron(COLOR_PAIR(constants::kColorSuccess));
    } else if (is_playing_) {
        status = "[PLAYING]";
        attron(COLOR_PAIR(constants::kColorHighlight));
    } else {
        status = "[PAUSED]";
        attron(COLOR_PAIR(constants::kColorCountdown));
    }
    game_->DrawCenteredText(status_y, status);
    attroff(COLOR_PAIR(constants::kColorSuccess) | COLOR_PAIR(constants::kColorHighlight) |
            COLOR_PAIR(constants::kColorCountdown));

    // Race stats
    int stats_y = status_y + 2;
    std::string stats =
        "Speed: " + std::to_string(static_cast<int>(race_result_.speed)) + " | " +
        "Accuracy: " + std::to_string(static_cast<int>(race_result_.accuracy)) + "% | " +
        "Position: " + utils::GetOrdinalSuffix(race_result_.finish_position);
    game_->DrawCenteredText(stats_y, stats);

    // Instructions
    game_->DrawCenteredText(height - 3, "Space: Play/Pause | R: Restart");
    game_->DrawCenteredText(height - 2, "ESC/Q: Back to Stats");
}

}  // namespace typeracer
