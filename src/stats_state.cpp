#include "stats_state.hpp"

#include "constants.hpp"
#include "game.hpp"
#include "menu_state.hpp"
#include "replay_state.hpp"
#include "utils.hpp"

namespace typeracer {

StatsState::StatsState(Game* game)
    : GameState(game),
      current_view_(View::kOverview),
      selected_index_(0),
      current_page_(0),
      selected_race_(nullptr) {}

void StatsState::OnEnter() {
    current_view_ = View::kOverview;
    selected_index_ = 0;
    current_page_ = 0;
    selected_race_ = nullptr;

    // Load first page of results
    page_results_ = game_->GetStatsManager().GetResultsPage(
        current_page_, constants::kStatsPerPage);
}

void StatsState::OnExit() {
    // Nothing to clean up
}

void StatsState::SelectPrevious() {
    if (selected_index_ > 0) {
        selected_index_--;
    }
}

void StatsState::SelectNext() {
    int max_index = 0;

    switch (current_view_) {
        case View::kOverview:
            max_index = 1;  // "Race History" and "Back"
            break;
        case View::kRaceHistory:
            max_index = static_cast<int>(page_results_.size());  // Races + back
            break;
        case View::kRaceDetail:
            max_index = 1;  // "Watch Replay" and "Back"
            break;
    }

    if (selected_index_ < max_index) {
        selected_index_++;
    }
}

void StatsState::ActivateSelection() {
    switch (current_view_) {
        case View::kOverview:
            if (selected_index_ == 0) {
                // View race history
                current_view_ = View::kRaceHistory;
                selected_index_ = 0;
                current_page_ = 0;
                page_results_ = game_->GetStatsManager().GetResultsPage(
                    current_page_, constants::kStatsPerPage);
            } else {
                // Back to menu
                game_->ChangeState(std::make_unique<MenuState>(game_));
            }
            break;

        case View::kRaceHistory:
            if (selected_index_ < static_cast<int>(page_results_.size())) {
                // Select a race to view
                selected_race_ = &page_results_[selected_index_];
                current_view_ = View::kRaceDetail;
                selected_index_ = 0;
            } else {
                // Back to overview
                GoBack();
            }
            break;

        case View::kRaceDetail:
            if (selected_index_ == 0 && selected_race_ != nullptr) {
                // Watch replay
                game_->ChangeState(
                    std::make_unique<ReplayState>(game_, *selected_race_));
            } else {
                // Back to history
                GoBack();
            }
            break;
    }
}

void StatsState::GoBack() {
    switch (current_view_) {
        case View::kOverview:
            game_->ChangeState(std::make_unique<MenuState>(game_));
            break;
        case View::kRaceHistory:
            current_view_ = View::kOverview;
            selected_index_ = 0;
            break;
        case View::kRaceDetail:
            current_view_ = View::kRaceHistory;
            selected_index_ = 0;
            break;
    }
}

void StatsState::NextPage() {
    if (current_view_ != View::kRaceHistory) {
        return;
    }

    int total_pages =
        game_->GetStatsManager().GetTotalPages(constants::kStatsPerPage);
    if (current_page_ < total_pages - 1) {
        current_page_++;
        page_results_ = game_->GetStatsManager().GetResultsPage(
            current_page_, constants::kStatsPerPage);
        selected_index_ = 0;
    }
}

void StatsState::PreviousPage() {
    if (current_view_ != View::kRaceHistory) {
        return;
    }

    if (current_page_ > 0) {
        current_page_--;
        page_results_ = game_->GetStatsManager().GetResultsPage(
            current_page_, constants::kStatsPerPage);
        selected_index_ = 0;
    }
}

bool StatsState::HandleInput(int ch) {
    switch (ch) {
        case KEY_UP:
            SelectPrevious();
            return true;
        case KEY_DOWN:
            SelectNext();
            return true;
        case KEY_LEFT:
            // In race history view, left arrow does page navigation
            // In other views, go back
            if (current_view_ == View::kRaceHistory) {
                PreviousPage();
            } else {
                GoBack();
            }
            return true;
        case KEY_RIGHT:
            // In race history view, right arrow does page navigation
            // In other views, activate selection
            if (current_view_ == View::kRaceHistory) {
                NextPage();
            } else {
                ActivateSelection();
            }
            return true;
        case '\n':
        case KEY_ENTER:
            ActivateSelection();
            return true;
        case constants::kKeyBack:
        case 'q':
        case 'Q':
            GoBack();
            return true;
        default:
            return false;
    }
}

void StatsState::Update() {
    // Stats view doesn't need continuous updates
}

void StatsState::Render() {
    game_->ClearScreen();

    switch (current_view_) {
        case View::kOverview:
            RenderOverview();
            break;
        case View::kRaceHistory:
            RenderRaceHistory();
            break;
        case View::kRaceDetail:
            RenderRaceDetail();
            break;
    }
}

void StatsState::RenderOverview() {
    int width = game_->GetTerminalWidth();
    int height = game_->GetTerminalHeight();

    game_->DrawCenteredText(2, "Statistics", A_BOLD);

    // Get aggregate stats
    auto stats = game_->GetStatsManager().GetAggregateStats();

    int y = 5;

    // Show aggregate stats
    game_->DrawCenteredText(y, "--- Overall Statistics ---");
    y += 2;

    std::string total_races = "Total Races: " + std::to_string(stats.total_races);
    game_->DrawCenteredText(y++, total_races);

    if (stats.total_races > 0) {
        std::string avg_speed =
            "Average Speed: " + std::to_string(static_cast<int>(stats.average_speed));
        game_->DrawCenteredText(y++, avg_speed);

        std::string avg_accuracy =
            "Average Accuracy: " +
            std::to_string(static_cast<int>(stats.average_accuracy)) + "%";
        game_->DrawCenteredText(y++, avg_accuracy);

        std::string best_speed =
            "Best Speed: " + std::to_string(static_cast<int>(stats.best_speed));
        game_->DrawCenteredText(y++, best_speed);

        std::string total_chars =
            "Total Characters Typed: " + std::to_string(stats.total_chars_typed);
        game_->DrawCenteredText(y++, total_chars);

        if (!stats.most_misspelled_words.empty()) {
            y++;
            game_->DrawCenteredText(y++, "Most Misspelled Words:");
            std::string words;
            for (size_t i = 0; i < stats.most_misspelled_words.size(); ++i) {
                if (i > 0) words += ", ";
                words += stats.most_misspelled_words[i];
            }
            attron(COLOR_PAIR(constants::kColorError));
            game_->DrawCenteredText(y++, words);
            attroff(COLOR_PAIR(constants::kColorError));
        }
    }

    // Menu options
    y = height - 8;
    game_->DrawCenteredText(y, "---");
    y += 2;

    // Race History option
    if (selected_index_ == 0) {
        attron(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
        game_->DrawCenteredText(y, "> View Race History <");
        attroff(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
    } else {
        game_->DrawCenteredText(y, "  View Race History  ");
    }
    y += 2;

    // Back option
    if (selected_index_ == 1) {
        attron(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
        game_->DrawCenteredText(y, "> Back to Menu <");
        attroff(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
    } else {
        game_->DrawCenteredText(y, "  Back to Menu  ");
    }

    game_->DrawCenteredText(height - 2, "Up/Down: Navigate | Enter: Select");
}

void StatsState::RenderRaceHistory() {
    int width = game_->GetTerminalWidth();
    int height = game_->GetTerminalHeight();

    game_->DrawCenteredText(2, "Race History", A_BOLD);

    int total_pages =
        game_->GetStatsManager().GetTotalPages(constants::kStatsPerPage);
    std::string page_info = "Page " + std::to_string(current_page_ + 1) + " of " +
                            std::to_string(total_pages);
    game_->DrawCenteredText(4, page_info);

    if (page_results_.empty()) {
        game_->DrawCenteredText(height / 2, "No race history yet.");
        game_->DrawCenteredText(height / 2 + 2, "Go race to see your stats here!");

        // Back option
        int y = height - 6;
        if (selected_index_ == 0) {
            attron(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
            game_->DrawCenteredText(y, "> Back <");
            attroff(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
        } else {
            game_->DrawCenteredText(y, "  Back  ");
        }
    } else {
        // Draw race list
        int y = 6;
        for (size_t i = 0; i < page_results_.size(); ++i) {
            const auto& race = page_results_[i];

            std::string mode_str =
                (race.mode == GameMode::kBasic) ? "Basic" : "Advanced";
            std::string line = race.date_time + " | " + mode_str + " | " +
                               std::to_string(static_cast<int>(race.speed)) + " | " +
                               std::to_string(static_cast<int>(race.accuracy)) + "% | " +
                               utils::GetOrdinalSuffix(race.finish_position);

            if (static_cast<int>(i) == selected_index_) {
                attron(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
                mvprintw(y, 2, "> %s", line.c_str());
                attroff(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
            } else {
                mvprintw(y, 2, "  %s", line.c_str());
            }
            y++;
        }

        // Back option
        y = height - 6;
        if (selected_index_ == static_cast<int>(page_results_.size())) {
            attron(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
            game_->DrawCenteredText(y, "> Back <");
            attroff(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
        } else {
            game_->DrawCenteredText(y, "  Back  ");
        }
    }

    game_->DrawCenteredText(height - 3, "Up/Down: Select | Left/Right: Page");
    game_->DrawCenteredText(height - 2, "Enter: View Details | ESC: Back");
}

void StatsState::RenderRaceDetail() {
    int width = game_->GetTerminalWidth();
    int height = game_->GetTerminalHeight();

    game_->DrawCenteredText(2, "Race Details", A_BOLD);

    if (selected_race_ == nullptr) {
        game_->DrawCenteredText(height / 2, "Error: No race selected");
        return;
    }

    int y = 5;

    // Race info
    game_->DrawCenteredText(y++, "Date: " + selected_race_->date_time);
    y++;

    std::string mode_str =
        (selected_race_->mode == GameMode::kBasic) ? "Basic" : "Advanced";
    game_->DrawCenteredText(y++, "Mode: " + mode_str);

    game_->DrawCenteredText(y++, "Language: " + selected_race_->language);
    y++;

    // Stats
    attron(A_BOLD);
    game_->DrawCenteredText(y++, "--- Results ---");
    attroff(A_BOLD);
    y++;

    game_->DrawCenteredText(
        y++, "Position: " + utils::GetOrdinalSuffix(selected_race_->finish_position));

    game_->DrawCenteredText(
        y++, "Speed: " + std::to_string(static_cast<int>(selected_race_->speed)));

    game_->DrawCenteredText(
        y++,
        "Accuracy: " + std::to_string(static_cast<int>(selected_race_->accuracy)) + "%");

    game_->DrawCenteredText(
        y++, "Duration: " + utils::FormatDuration(selected_race_->duration_ms));

    game_->DrawCenteredText(
        y++, "Characters: " + std::to_string(selected_race_->correct_chars) + "/" +
                 std::to_string(selected_race_->total_chars));

    // Misspelled words
    if (!selected_race_->misspelled_words.empty()) {
        y++;
        attron(COLOR_PAIR(constants::kColorError));
        std::string misspelled = "Misspelled: ";
        for (size_t i = 0;
             i < selected_race_->misspelled_words.size() && i < 5; ++i) {
            if (i > 0) misspelled += ", ";
            misspelled += selected_race_->misspelled_words[i];
        }
        if (selected_race_->misspelled_words.size() > 5) {
            misspelled += "...";
        }
        game_->DrawCenteredText(y++, misspelled);
        attroff(COLOR_PAIR(constants::kColorError));
    }

    // Options
    y = height - 8;

    // Watch replay option
    if (selected_index_ == 0) {
        attron(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
        game_->DrawCenteredText(y, "> Watch Replay <");
        attroff(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
    } else {
        game_->DrawCenteredText(y, "  Watch Replay  ");
    }
    y += 2;

    // Back option
    if (selected_index_ == 1) {
        attron(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
        game_->DrawCenteredText(y, "> Back <");
        attroff(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
    } else {
        game_->DrawCenteredText(y, "  Back  ");
    }

    game_->DrawCenteredText(height - 2, "Up/Down: Navigate | Enter: Select | ESC: Back");
}

}  // namespace typeracer
