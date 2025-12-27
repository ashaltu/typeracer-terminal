#include "menu_state.hpp"

#include "constants.hpp"
#include "game.hpp"
#include "race_state.hpp"
#include "settings_state.hpp"
#include "stats_state.hpp"

namespace typeracer {

MenuState::MenuState(Game* game) : GameState(game), selected_index_(0) {
    menu_items_ = {
        {"Basic Race", MenuOption::kBasicRace},
        {"Advanced Race", MenuOption::kAdvancedRace},
        {"Settings", MenuOption::kSettings},
        {"Statistics", MenuOption::kStats},
        {"Quit", MenuOption::kQuit}
    };
}

void MenuState::OnEnter() {
    // Refresh language adapter in case it changed in settings
    game_->SetLanguage(game_->GetSettingsManager().GetSettings().language);
}

void MenuState::OnExit() {
    // Nothing to clean up
}

void MenuState::SelectPrevious() {
    if (selected_index_ > 0) {
        selected_index_--;
    } else {
        selected_index_ = static_cast<int>(menu_items_.size()) - 1;
    }
}

void MenuState::SelectNext() {
    if (selected_index_ < static_cast<int>(menu_items_.size()) - 1) {
        selected_index_++;
    } else {
        selected_index_ = 0;
    }
}

void MenuState::ActivateSelection() {
    if (selected_index_ < 0 ||
        selected_index_ >= static_cast<int>(menu_items_.size())) {
        return;
    }

    MenuOption option = menu_items_[selected_index_].option;

    switch (option) {
        case MenuOption::kBasicRace:
            game_->ChangeState(
                std::make_unique<RaceState>(game_, GameMode::kBasic));
            break;
        case MenuOption::kAdvancedRace:
            game_->ChangeState(
                std::make_unique<RaceState>(game_, GameMode::kAdvanced));
            break;
        case MenuOption::kSettings:
            game_->ChangeState(std::make_unique<SettingsState>(game_));
            break;
        case MenuOption::kStats:
            game_->ChangeState(std::make_unique<StatsState>(game_));
            break;
        case MenuOption::kQuit:
            game_->RequestQuit();
            break;
    }
}

bool MenuState::HandleInput(int ch) {
    switch (ch) {
        case KEY_UP:
            SelectPrevious();
            return true;
        case KEY_DOWN:
            SelectNext();
            return true;
        case KEY_RIGHT:
        case '\n':
        case KEY_ENTER:
            ActivateSelection();
            return true;
        case 'q':
        case 'Q':
            game_->RequestQuit();
            return true;
        default:
            return false;
    }
}

void MenuState::Update() {
    // Menu doesn't need continuous updates
}

void MenuState::Render() {
    game_->ClearScreen();

    int width = game_->GetTerminalWidth();
    int height = game_->GetTerminalHeight();

    // Draw title
    std::string title = "TypeRacer";
    game_->DrawCenteredText(2, title, A_BOLD);

    // Draw subtitle with current language
    std::string subtitle =
        "Language: " + game_->GetLanguageAdapter()->GetDisplayName();
    game_->DrawCenteredText(4, subtitle);

    // Calculate menu position
    int menu_start_y = height / 2 - static_cast<int>(menu_items_.size()) / 2;

    // Draw menu items
    for (size_t i = 0; i < menu_items_.size(); ++i) {
        int y = menu_start_y + static_cast<int>(i);
        std::string label = menu_items_[i].label;

        if (static_cast<int>(i) == selected_index_) {
            // Highlighted item
            std::string display = "> " + label + " <";
            attron(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
            game_->DrawCenteredText(y, display);
            attroff(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
        } else {
            std::string display = "  " + label + "  ";
            game_->DrawCenteredText(y, display);
        }
    }

    // Draw instructions
    std::string instructions = "Use arrow keys to navigate, Enter to select";
    game_->DrawCenteredText(height - 2, instructions);
}

}  // namespace typeracer
