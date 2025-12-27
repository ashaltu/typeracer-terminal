#ifndef TYPERACER_SETTINGS_STATE_HPP
#define TYPERACER_SETTINGS_STATE_HPP

#include <string>
#include <vector>

#include "game_state.hpp"

namespace typeracer {

class SettingsState : public GameState {
 public:
    explicit SettingsState(Game* game);
    ~SettingsState() override = default;

    void OnEnter() override;
    void OnExit() override;
    bool HandleInput(int ch) override;
    void Update() override;
    void Render() override;

 private:
    enum class SettingType {
        kLanguage,
        kCarEmoji,
        kBack
    };

    struct SettingItem {
        std::string label;
        SettingType type;
        std::vector<std::string> options;
        int current_option_index;
    };

    void SelectPrevious();
    void SelectNext();
    void ChangeOption(int direction);
    void ApplySettings();

    std::vector<SettingItem> settings_;
    int selected_index_;
};

}  // namespace typeracer

#endif  // TYPERACER_SETTINGS_STATE_HPP
