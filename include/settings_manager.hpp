#ifndef TYPERACER_SETTINGS_MANAGER_HPP
#define TYPERACER_SETTINGS_MANAGER_HPP

#include <string>

#include "types.hpp"

namespace typeracer {

class SettingsManager {
 public:
    SettingsManager();
    ~SettingsManager() = default;

    // Load settings from file
    bool Load();

    // Save settings to file
    bool Save();

    // Get current settings
    const UserSettings& GetSettings() const { return settings_; }

    // Set language
    void SetLanguage(const std::string& language);

    // Set car emoji
    void SetCarEmoji(const std::string& emoji);

    // Get settings path
    std::string GetSettingsPath() const;

 private:
    UserSettings settings_;
    std::string config_dir_;

    void InitializeDefaults();
    void EnsureConfigDir();
};

}  // namespace typeracer

#endif  // TYPERACER_SETTINGS_MANAGER_HPP
