#include "settings_manager.hpp"

#include <fstream>

#include <nlohmann/json.hpp>

#include "constants.hpp"
#include "utils.hpp"

namespace typeracer {

SettingsManager::SettingsManager() {
    config_dir_ = utils::ExpandPath(constants::kConfigDir);
    InitializeDefaults();
    EnsureConfigDir();
    Load();
}

void SettingsManager::InitializeDefaults() {
    settings_.language = constants::kDefaultLanguage;
    settings_.car_emoji = constants::kDefaultCarEmoji;
}

void SettingsManager::EnsureConfigDir() {
    utils::EnsureDirectoryExists(config_dir_);
}

std::string SettingsManager::GetSettingsPath() const {
    return config_dir_ + constants::kSettingsFile;
}

bool SettingsManager::Load() {
    std::string path = GetSettingsPath();
    std::ifstream file(path);

    if (!file.is_open()) {
        return false;
    }

    try {
        nlohmann::json json_data;
        file >> json_data;

        if (json_data.contains("language") && json_data["language"].is_string()) {
            settings_.language = json_data["language"].get<std::string>();
        }

        if (json_data.contains("car_emoji") && json_data["car_emoji"].is_string()) {
            settings_.car_emoji = json_data["car_emoji"].get<std::string>();
        }

        return true;
    } catch (const nlohmann::json::exception&) {
        return false;
    }
}

bool SettingsManager::Save() {
    EnsureConfigDir();

    std::string path = GetSettingsPath();
    std::ofstream file(path);

    if (!file.is_open()) {
        return false;
    }

    try {
        nlohmann::json json_data;
        json_data["language"] = settings_.language;
        json_data["car_emoji"] = settings_.car_emoji;

        file << json_data.dump(4);
        return true;
    } catch (const nlohmann::json::exception&) {
        return false;
    }
}

void SettingsManager::SetLanguage(const std::string& language) {
    settings_.language = language;
    Save();
}

void SettingsManager::SetCarEmoji(const std::string& emoji) {
    settings_.car_emoji = emoji;
    Save();
}

}  // namespace typeracer
