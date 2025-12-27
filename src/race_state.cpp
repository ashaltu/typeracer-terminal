#include "race_state.hpp"

#include <algorithm>
#include <random>

#include "constants.hpp"
#include "game.hpp"
#include "menu_state.hpp"
#include "utils.hpp"

namespace typeracer {

RaceState::RaceState(Game* game, GameMode mode)
    : GameState(game),
      mode_(mode),
      status_(RaceStatus::kCountdown),
      total_characters_(0),
      player_progress_(0.0),
      player_speed_(0.0),
      player_position_(0),
      player_finished_(false),
      next_position_(1),
      countdown_value_(constants::kCountdownStart),
      expected_continuation_bytes_(0) {}

void RaceState::OnEnter() {
    InitializeRace();
    StartCountdown();
}

void RaceState::OnExit() {
    recorder_.Stop();
}

void RaceState::InitializeRace() {
    // Get player's car emoji from settings
    player_emoji_ = game_->GetSettingsManager().GetSettings().car_emoji;

    // Reset player state
    player_progress_ = 0.0;
    player_speed_ = 0.0;
    player_position_ = 0;
    player_finished_ = false;
    next_position_ = 1;

    // Generate race text
    GenerateRaceText();

    // Initialize bots
    InitializeBots();

    // Setup input field
    input_field_.SetTargetText(race_text_);
    input_field_.SetLanguageAdapter(game_->GetLanguageAdapter());

    // Setup race track
    int track_height = RaceTrack::GetRequiredHeight(constants::kTotalRacers);
    int track_width = game_->GetTerminalWidth() - 4;
    race_track_.SetBounds(2, 2, track_width, track_height);
    race_track_.SetSpeedUnit(game_->GetLanguageAdapter()->GetSpeedUnit());

    // Clear input buffer
    input_buffer_.clear();
    expected_continuation_bytes_ = 0;
}

void RaceState::InitializeBots() {
    bots_.clear();

    // Create shuffled list of bot names
    std::vector<std::string> available_names = constants::kBotNames;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::shuffle(available_names.begin(), available_names.end(), gen);

    // Create shuffled list of car emojis (excluding player's car)
    std::vector<std::string> available_emojis;
    for (const auto& emoji : constants::kCarEmojis) {
        if (emoji != player_emoji_) {
            available_emojis.push_back(emoji);
        }
    }
    std::shuffle(available_emojis.begin(), available_emojis.end(), gen);

    // Create bots
    for (int i = 0; i < constants::kBotCount; ++i) {
        std::string name = available_names[i % available_names.size()];
        std::string emoji = available_emojis[i % available_emojis.size()];

        auto bot = std::make_unique<Bot>(name, emoji);
        bot->Initialize(total_characters_);
        bots_.push_back(std::move(bot));
    }
}

void RaceState::GenerateRaceText() {
    auto* adapter = game_->GetLanguageAdapter();
    if (!adapter) {
        race_text_ = "Error: No language adapter";
        total_characters_ = static_cast<int>(race_text_.size());
        return;
    }

    // Get random number of sentences within range
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> count_dist(constants::kMinSentencesPerRace,
                                                   constants::kMaxSentencesPerRace);
    int sentence_count = count_dist(gen);

    // Get sentences for the mode
    auto sentences = adapter->GetRaceSentences(mode_, sentence_count);

    // Combine sentences with space
    race_text_.clear();
    for (size_t i = 0; i < sentences.size(); ++i) {
        if (i > 0) {
            race_text_ += " ";
        }
        race_text_ += sentences[i];
    }

    total_characters_ = static_cast<int>(utils::Utf8Length(race_text_));
}

void RaceState::StartCountdown() {
    status_ = RaceStatus::kCountdown;
    countdown_value_ = constants::kCountdownStart;
    countdown_start_ = std::chrono::steady_clock::now();
    race_track_.SetHighlighted(false);
}

void RaceState::StartRace() {
    status_ = RaceStatus::kRacing;
    race_start_ = std::chrono::steady_clock::now();
    race_track_.SetHighlighted(true);
    recorder_.Start();
}

void RaceState::UpdateCountdown() {
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                       now - countdown_start_)
                       .count();

    int new_countdown =
        constants::kCountdownStart -
        static_cast<int>(elapsed / constants::kCountdownIntervalMs);

    if (new_countdown != countdown_value_) {
        countdown_value_ = new_countdown;
    }

    if (countdown_value_ <= 0) {
        StartRace();
    }
}

void RaceState::UpdateRace() {
    auto now = std::chrono::steady_clock::now();
    int64_t elapsed_ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(now - race_start_)
            .count();

    // Update player progress and speed (only if not finished)
    if (!player_finished_) {
        int typed_chars = input_field_.GetCorrectChars();
        if (total_characters_ > 0) {
            player_progress_ = static_cast<double>(typed_chars) / total_characters_;
        }

        // Calculate player speed
        if (elapsed_ms > 0) {
            player_speed_ =
                game_->GetLanguageAdapter()->CalculateSpeed(typed_chars, elapsed_ms);
        }
    }

    // Update bots
    for (auto& bot : bots_) {
        bot->Update(elapsed_ms);

        // Check if bot just finished
        if (bot->HasFinished() && bot->GetPosition() == 0) {
            bot->SetPosition(next_position_++);
        }
    }

    // Check if player finished
    if (input_field_.IsComplete() && !player_finished_) {
        player_finished_ = true;
        player_position_ = next_position_++;
        recorder_.Stop();

        // Calculate final speed based on actual typing duration
        int64_t finish_duration = recorder_.GetDuration();
        if (finish_duration > 0) {
            player_speed_ = game_->GetLanguageAdapter()->CalculateSpeed(
                input_field_.GetCorrectChars(), finish_duration);
        }
    }

    // Check for race completion
    CheckRaceCompletion();
}

void RaceState::CheckRaceCompletion() {
    bool all_finished = player_finished_;
    for (const auto& bot : bots_) {
        if (!bot->HasFinished()) {
            all_finished = false;
            break;
        }
    }

    if (all_finished && status_ != RaceStatus::kFinished) {
        status_ = RaceStatus::kFinished;
        SaveResults();
    }
}

void RaceState::AssignPositions() {
    // Positions are assigned as racers finish
}

void RaceState::SaveResults() {
    result_.id = utils::GenerateId();
    result_.language = game_->GetLanguageAdapter()->GetLanguageCode();
    result_.mode = mode_;
    result_.date_time = utils::GetCurrentDateTime();
    result_.timestamp = utils::GetCurrentTimestampMs();
    result_.speed = player_speed_;
    result_.accuracy = input_field_.GetAccuracy() * 100.0;
    result_.total_chars = total_characters_;
    result_.correct_chars = input_field_.GetCorrectChars();
    result_.duration_ms = recorder_.GetDuration();
    result_.misspelled_words = input_field_.GetMisspelledWords();
    result_.keystrokes = recorder_.GetKeystrokes();
    result_.race_text = race_text_;
    result_.finish_position = player_position_;

    game_->GetStatsManager().AddRaceResult(result_);
}

std::vector<Racer> RaceState::BuildRacerList() const {
    std::vector<Racer> racers;

    // Player racer
    Racer player;
    player.name = "YOU";
    player.emoji = player_emoji_;
    player.progress = player_progress_;
    player.speed = player_speed_;
    player.position = player_position_;
    player.is_player = true;
    player.finished = player_finished_;
    racers.push_back(player);

    // Bot racers
    for (const auto& bot : bots_) {
        racers.push_back(bot->GetRacer());
    }

    return racers;
}

char32_t RaceState::ConvertInputToChar(int ch) {
    // Handle multi-byte UTF-8 input
    if (ch < 0 || ch > 255) {
        return 0;
    }

    unsigned char byte = static_cast<unsigned char>(ch);

    // Check if this is a continuation byte
    if (expected_continuation_bytes_ > 0) {
        if ((byte & 0xC0) == 0x80) {
            input_buffer_ += static_cast<char>(byte);
            expected_continuation_bytes_--;

            if (expected_continuation_bytes_ == 0) {
                // Complete UTF-8 sequence
                std::u32string u32 = utils::Utf8ToUtf32(input_buffer_);
                input_buffer_.clear();
                if (!u32.empty()) {
                    return u32[0];
                }
            }
            return 0;  // Not complete yet
        } else {
            // Invalid sequence, reset
            input_buffer_.clear();
            expected_continuation_bytes_ = 0;
        }
    }

    // Check for start of multi-byte sequence
    if ((byte & 0x80) == 0) {
        // ASCII character
        return static_cast<char32_t>(byte);
    } else if ((byte & 0xE0) == 0xC0) {
        // 2-byte sequence
        input_buffer_ = static_cast<char>(byte);
        expected_continuation_bytes_ = 1;
        return 0;
    } else if ((byte & 0xF0) == 0xE0) {
        // 3-byte sequence
        input_buffer_ = static_cast<char>(byte);
        expected_continuation_bytes_ = 2;
        return 0;
    } else if ((byte & 0xF8) == 0xF0) {
        // 4-byte sequence
        input_buffer_ = static_cast<char>(byte);
        expected_continuation_bytes_ = 3;
        return 0;
    }

    return 0;
}

bool RaceState::HandleInput(int ch) {
    if (ch == ERR) {
        return false;
    }

    // Handle escape to return to menu (always available)
    if (ch == constants::kKeyBack) {
        game_->PopState();
        return true;
    }

    // Handle 'n' for new race when finished
    if (status_ == RaceStatus::kFinished && ch == constants::kKeyNewRace) {
        InitializeRace();
        StartCountdown();
        return true;
    }

    // Handle 'q' to quit - only when NOT actively racing
    if (status_ != RaceStatus::kRacing && ch == constants::kKeyQuit) {
        game_->PopState();
        return true;
    }

    // Only process typing input during race
    if (status_ != RaceStatus::kRacing) {
        return false;
    }

    // Handle backspace
    if (ch == KEY_BACKSPACE || ch == 127 || ch == 8) {
        input_field_.ProcessBackspace();
        return true;
    }

    // Convert input to UTF-32 character
    char32_t char_input = ConvertInputToChar(ch);
    if (char_input == 0) {
        return false;  // Incomplete sequence or invalid
    }

    // Process the character
    bool accepted = input_field_.ProcessInput(char_input);
    recorder_.RecordKeystroke(char_input, accepted);

    return true;
}

void RaceState::Update() {
    switch (status_) {
        case RaceStatus::kCountdown:
            UpdateCountdown();
            break;
        case RaceStatus::kRacing:
            UpdateRace();
            break;
        case RaceStatus::kFinished:
            // Nothing to update
            break;
    }
}

void RaceState::Render() {
    game_->ClearScreen();

    int width = game_->GetTerminalWidth();
    int height = game_->GetTerminalHeight();

    // Draw title
    std::string title = (mode_ == GameMode::kBasic) ? "Basic Race" : "Advanced Race";
    title += " [" + game_->GetLanguageAdapter()->GetDisplayName() + "]";
    game_->DrawCenteredText(0, title, A_BOLD);

    // Calculate layout
    int track_height = RaceTrack::GetRequiredHeight(constants::kTotalRacers);
    int track_width = width - 4;
    int track_y = 2;

    // Update and render race track
    race_track_.SetBounds(track_y, 2, track_width, track_height);
    race_track_.SetRacers(BuildRacerList());
    race_track_.Render();

    // Render input field below track (with dynamic height for text wrapping)
    int input_y = track_y + track_height + 1;
    input_field_.SetBounds(input_y, 2, track_width, 4);  // Set width first
    int input_height = input_field_.GetRequiredHeight();
    // Limit height to avoid overflow
    int max_input_height = height - input_y - 4;
    if (input_height > max_input_height) {
        input_height = max_input_height;
    }
    if (input_height < 4) {
        input_height = 4;
    }
    input_field_.SetBounds(input_y, 2, track_width, input_height);
    input_field_.Render();

    // Render status/instructions
    int status_y = input_y + input_height + 1;

    switch (status_) {
        case RaceStatus::kCountdown:
            RenderCountdown();
            break;
        case RaceStatus::kRacing: {
            std::string status = "Type the text above! | ESC: Menu | Q: Quit";
            game_->DrawCenteredText(status_y, status);
            break;
        }
        case RaceStatus::kFinished:
            RenderRaceComplete();
            break;
    }
}

void RaceState::RenderCountdown() {
    int width = game_->GetTerminalWidth();
    int height = game_->GetTerminalHeight();
    int center_y = height / 2;

    std::string countdown_text;
    if (countdown_value_ > 0) {
        countdown_text = std::to_string(countdown_value_);
    } else {
        countdown_text = "GO!";
    }

    attron(COLOR_PAIR(constants::kColorCountdown) | A_BOLD);
    game_->DrawCenteredText(center_y, countdown_text);
    attroff(COLOR_PAIR(constants::kColorCountdown) | A_BOLD);

    game_->DrawCenteredText(center_y + 2, "Get ready to type!");
}

void RaceState::RenderRaceComplete() {
    int width = game_->GetTerminalWidth();
    int track_height = RaceTrack::GetRequiredHeight(constants::kTotalRacers);
    int input_height = 4;
    int result_y = 2 + track_height + 1 + input_height + 2;

    // Show position
    std::string position_text = "You finished in " +
                                utils::GetOrdinalSuffix(player_position_) +
                                " place!";

    int pos_attr = A_BOLD;
    if (player_position_ == 1) {
        pos_attr |= COLOR_PAIR(constants::kColorSuccess);
    } else if (player_position_ <= 3) {
        pos_attr |= COLOR_PAIR(constants::kColorHighlight);
    }

    attron(pos_attr);
    game_->DrawCenteredText(result_y, position_text);
    attroff(pos_attr);

    // Show stats
    std::string speed_unit = game_->GetLanguageAdapter()->GetSpeedUnit();
    std::string speed_text = "Speed: " + std::to_string(static_cast<int>(player_speed_)) +
                             " " + speed_unit;
    std::string accuracy_text =
        "Accuracy: " + std::to_string(static_cast<int>(input_field_.GetAccuracy() * 100)) + "%";
    std::string duration_text = "Time: " + utils::FormatDuration(recorder_.GetDuration());

    game_->DrawCenteredText(result_y + 2, speed_text);
    game_->DrawCenteredText(result_y + 3, accuracy_text);
    game_->DrawCenteredText(result_y + 4, duration_text);

    // Show misspelled words if any
    auto misspelled = input_field_.GetMisspelledWords();
    if (!misspelled.empty()) {
        std::string misspelled_text = "Misspelled: ";
        for (size_t i = 0; i < misspelled.size() && i < 5; ++i) {
            if (i > 0) misspelled_text += ", ";
            misspelled_text += misspelled[i];
        }
        if (misspelled.size() > 5) {
            misspelled_text += "...";
        }

        attron(COLOR_PAIR(constants::kColorError));
        game_->DrawCenteredText(result_y + 6, misspelled_text);
        attroff(COLOR_PAIR(constants::kColorError));
    }

    // Instructions
    game_->DrawCenteredText(result_y + 8, "Press 'n' for new race | ESC: Menu | Q: Quit");
}

}  // namespace typeracer
