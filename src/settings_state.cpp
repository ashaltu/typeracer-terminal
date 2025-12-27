#include "settings_state.hpp"

#include <algorithm>

#include "constants.hpp"
#include "game.hpp"
#include "language_adapter.hpp"
#include "menu_state.hpp"

namespace typeracer {

SettingsState::SettingsState(Game* game) : GameState(game), selected_index_(0) {}

void SettingsState::OnEnter() {
    settings_.clear();

    // Language setting
    SettingItem language_item;
    language_item.label = "Language";
    language_item.type = SettingType::kLanguage;
    language_item.options = GetAvailableLanguages();
    language_item.current_option_index = 0;

    // Find current language index
    std::string current_lang =
        game_->GetSettingsManager().GetSettings().language;
    for (size_t i = 0; i < language_item.options.size(); ++i) {
        if (language_item.options[i] == current_lang) {
            language_item.current_option_index = static_cast<int>(i);
            break;
        }
    }
    settings_.push_back(language_item);

    // Car emoji setting
    SettingItem car_item;
    car_item.label = "Car";
    car_item.type = SettingType::kCarEmoji;
    car_item.options = constants::kCarEmojis;
    car_item.current_option_index = 0;

    // Find current car index
    std::string current_car =
        game_->GetSettingsManager().GetSettings().car_emoji;
    for (size_t i = 0; i < car_item.options.size(); ++i) {
        if (car_item.options[i] == current_car) {
            car_item.current_option_index = static_cast<int>(i);
            break;
        }
    }
    settings_.push_back(car_item);

    // Back option
    SettingItem back_item;
    back_item.label = "Back to Menu";
    back_item.type = SettingType::kBack;
    back_item.current_option_index = 0;
    settings_.push_back(back_item);

    selected_index_ = 0;
}

void SettingsState::OnExit() {
    ApplySettings();
}

void SettingsState::SelectPrevious() {
    if (selected_index_ > 0) {
        selected_index_--;
    } else {
        selected_index_ = static_cast<int>(settings_.size()) - 1;
    }
}

void SettingsState::SelectNext() {
    if (selected_index_ < static_cast<int>(settings_.size()) - 1) {
        selected_index_++;
    } else {
        selected_index_ = 0;
    }
}

void SettingsState::ChangeOption(int direction) {
    if (selected_index_ < 0 ||
        selected_index_ >= static_cast<int>(settings_.size())) {
        return;
    }

    SettingItem& item = settings_[selected_index_];
    if (item.options.empty()) {
        return;
    }

    int new_index = item.current_option_index + direction;
    if (new_index < 0) {
        new_index = static_cast<int>(item.options.size()) - 1;
    } else if (new_index >= static_cast<int>(item.options.size())) {
        new_index = 0;
    }

    item.current_option_index = new_index;

    // Apply immediately for live preview
    ApplySettings();
}

void SettingsState::ApplySettings() {
    for (const auto& item : settings_) {
        if (item.options.empty()) {
            continue;
        }

        std::string value = item.options[item.current_option_index];

        switch (item.type) {
            case SettingType::kLanguage:
                game_->GetSettingsManager().SetLanguage(value);
                game_->SetLanguage(value);
                break;
            case SettingType::kCarEmoji:
                game_->GetSettingsManager().SetCarEmoji(value);
                break;
            case SettingType::kBack:
                break;
        }
    }
}

bool SettingsState::HandleInput(int ch) {
    switch (ch) {
        case KEY_UP:
            SelectPrevious();
            return true;
        case KEY_DOWN:
            SelectNext();
            return true;
        case KEY_LEFT:
            // If on Back option or option with no choices, go back
            if (selected_index_ >= 0 &&
                selected_index_ < static_cast<int>(settings_.size())) {
                if (settings_[selected_index_].type == SettingType::kBack ||
                    settings_[selected_index_].options.empty()) {
                    game_->ChangeState(std::make_unique<MenuState>(game_));
                    return true;
                }
            }
            ChangeOption(-1);
            return true;
        case KEY_RIGHT:
            ChangeOption(1);
            return true;
        case '\n':
        case KEY_ENTER:
            if (selected_index_ >= 0 &&
                selected_index_ < static_cast<int>(settings_.size())) {
                if (settings_[selected_index_].type == SettingType::kBack) {
                    game_->ChangeState(std::make_unique<MenuState>(game_));
                }
            }
            return true;
        case constants::kKeyBack:
        case 'q':
        case 'Q':
            game_->ChangeState(std::make_unique<MenuState>(game_));
            return true;
        default:
            return false;
    }
}

void SettingsState::Update() {
    // Settings don't need continuous updates
}

void SettingsState::Render() {
    game_->ClearScreen();

    int width = game_->GetTerminalWidth();
    int height = game_->GetTerminalHeight();

    // Draw title
    game_->DrawCenteredText(2, "Settings", A_BOLD);

    // Calculate settings position
    int settings_start_y = height / 2 - static_cast<int>(settings_.size());

    // Draw settings
    for (size_t i = 0; i < settings_.size(); ++i) {
        int y = settings_start_y + static_cast<int>(i) * 2;
        const SettingItem& item = settings_[i];

        bool is_selected = (static_cast<int>(i) == selected_index_);

        // Draw label
        std::string label = item.label;
        if (is_selected) {
            attron(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
        }

        if (item.type == SettingType::kBack) {
            // Back option - center it
            std::string display = is_selected ? "> " + label + " <" : "  " + label + "  ";
            game_->DrawCenteredText(y, display);
        } else {
            // Setting with options
            std::string current_value;
            if (!item.options.empty()) {
                current_value = item.options[item.current_option_index];

                // For language, show display name
                if (item.type == SettingType::kLanguage) {
                    auto adapter = CreateLanguageAdapter(current_value);
                    current_value = adapter->GetDisplayName();
                }
            }

            std::string display;
            if (is_selected) {
                display = "> " + label + ": < " + current_value + " > <";
            } else {
                display = "  " + label + ":   " + current_value + "   ";
            }
            game_->DrawCenteredText(y, display);
        }

        if (is_selected) {
            attroff(COLOR_PAIR(constants::kColorHighlight) | A_BOLD);
        }
    }

    // Draw instructions
    game_->DrawCenteredText(height - 3, "Up/Down: Navigate | Left/Right: Change");
    game_->DrawCenteredText(height - 2, "Enter: Select | ESC/Q: Back to Menu");
}

}  // namespace typeracer
