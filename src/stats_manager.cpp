#include "stats_manager.hpp"

#include <algorithm>
#include <fstream>
#include <limits>
#include <map>

#include <nlohmann/json.hpp>

#include "constants.hpp"
#include "utils.hpp"

namespace typeracer {

StatsManager::StatsManager() {
    config_dir_ = utils::ExpandPath(constants::kConfigDir);
    EnsureConfigDir();
    Load();
}

void StatsManager::EnsureConfigDir() {
    utils::EnsureDirectoryExists(config_dir_);
}

std::string StatsManager::GetStatsPath() const {
    return config_dir_ + constants::kStatsFile;
}

bool StatsManager::Load() {
    std::string path = GetStatsPath();
    std::ifstream file(path);

    if (!file.is_open()) {
        return false;
    }

    try {
        nlohmann::json json_data;
        file >> json_data;

        results_.clear();

        if (json_data.contains("races") && json_data["races"].is_array()) {
            for (const auto& race_json : json_data["races"]) {
                RaceResult result;

                result.id = race_json.value("id", "");
                result.language = race_json.value("language", "english");
                result.mode = race_json.value("mode", 0) == 0 ? GameMode::kBasic
                                                              : GameMode::kAdvanced;
                result.date_time = race_json.value("date_time", "");
                result.timestamp = race_json.value("timestamp", 0LL);
                result.speed = race_json.value("speed", 0.0);
                result.accuracy = race_json.value("accuracy", 0.0);
                result.total_chars = race_json.value("total_chars", 0);
                result.correct_chars = race_json.value("correct_chars", 0);
                result.duration_ms = race_json.value("duration_ms", 0LL);
                result.race_text = race_json.value("race_text", "");
                result.finish_position = race_json.value("finish_position", 0);

                if (race_json.contains("misspelled_words") &&
                    race_json["misspelled_words"].is_array()) {
                    for (const auto& word : race_json["misspelled_words"]) {
                        if (word.is_string()) {
                            result.misspelled_words.push_back(
                                word.get<std::string>());
                        }
                    }
                }

                if (race_json.contains("keystrokes") &&
                    race_json["keystrokes"].is_array()) {
                    for (const auto& ks : race_json["keystrokes"]) {
                        KeystrokeRecord record;
                        record.character = ks.value("character", 0U);
                        record.timestamp_ms = ks.value("timestamp_ms", 0LL);
                        record.was_correct = ks.value("was_correct", true);
                        result.keystrokes.push_back(record);
                    }
                }

                results_.push_back(result);
            }
        }

        SortResults();
        return true;
    } catch (const nlohmann::json::exception&) {
        return false;
    }
}

bool StatsManager::Save() {
    EnsureConfigDir();

    std::string path = GetStatsPath();
    std::ofstream file(path);

    if (!file.is_open()) {
        return false;
    }

    try {
        nlohmann::json json_data;
        nlohmann::json races_array = nlohmann::json::array();

        for (const auto& result : results_) {
            nlohmann::json race_json;

            race_json["id"] = result.id;
            race_json["language"] = result.language;
            race_json["mode"] = (result.mode == GameMode::kBasic) ? 0 : 1;
            race_json["date_time"] = result.date_time;
            race_json["timestamp"] = result.timestamp;
            race_json["speed"] = result.speed;
            race_json["accuracy"] = result.accuracy;
            race_json["total_chars"] = result.total_chars;
            race_json["correct_chars"] = result.correct_chars;
            race_json["duration_ms"] = result.duration_ms;
            race_json["race_text"] = result.race_text;
            race_json["finish_position"] = result.finish_position;

            nlohmann::json misspelled_array = nlohmann::json::array();
            for (const auto& word : result.misspelled_words) {
                misspelled_array.push_back(word);
            }
            race_json["misspelled_words"] = misspelled_array;

            nlohmann::json keystrokes_array = nlohmann::json::array();
            for (const auto& ks : result.keystrokes) {
                nlohmann::json ks_json;
                ks_json["character"] = static_cast<unsigned int>(ks.character);
                ks_json["timestamp_ms"] = ks.timestamp_ms;
                ks_json["was_correct"] = ks.was_correct;
                keystrokes_array.push_back(ks_json);
            }
            race_json["keystrokes"] = keystrokes_array;

            races_array.push_back(race_json);
        }

        json_data["races"] = races_array;
        file << json_data.dump(2);

        return true;
    } catch (const nlohmann::json::exception&) {
        return false;
    }
}

void StatsManager::AddRaceResult(const RaceResult& result) {
    results_.push_back(result);
    SortResults();
    Save();
}

std::vector<RaceResult> StatsManager::GetAllResults() const {
    return results_;
}

std::vector<RaceResult> StatsManager::GetResultsPage(int page,
                                                      int per_page) const {
    std::vector<RaceResult> page_results;

    int start_index = page * per_page;
    int end_index = std::min(start_index + per_page,
                             static_cast<int>(results_.size()));

    for (int i = start_index; i < end_index; ++i) {
        page_results.push_back(results_[i]);
    }

    return page_results;
}

int StatsManager::GetTotalRaces() const {
    return static_cast<int>(results_.size());
}

int StatsManager::GetTotalPages(int per_page) const {
    if (results_.empty() || per_page <= 0) {
        return 1;
    }
    return (static_cast<int>(results_.size()) + per_page - 1) / per_page;
}

AggregateStats StatsManager::GetAggregateStats() const {
    AggregateStats stats;
    stats.average_speed = 0.0;
    stats.average_accuracy = 0.0;
    stats.total_races = static_cast<int>(results_.size());
    stats.total_chars_typed = 0;
    stats.best_speed = 0.0;
    stats.worst_speed = std::numeric_limits<double>::max();

    if (results_.empty()) {
        stats.worst_speed = 0.0;
        return stats;
    }

    double total_speed = 0.0;
    double total_accuracy = 0.0;
    std::map<std::string, int> word_counts;

    for (const auto& result : results_) {
        total_speed += result.speed;
        total_accuracy += result.accuracy;
        stats.total_chars_typed += result.total_chars;

        if (result.speed > stats.best_speed) {
            stats.best_speed = result.speed;
        }
        if (result.speed < stats.worst_speed) {
            stats.worst_speed = result.speed;
        }

        for (const auto& word : result.misspelled_words) {
            word_counts[word]++;
        }
    }

    stats.average_speed = total_speed / results_.size();
    stats.average_accuracy = total_accuracy / results_.size();

    // Get top 5 most misspelled words
    std::vector<std::pair<std::string, int>> sorted_words(word_counts.begin(),
                                                           word_counts.end());
    std::sort(sorted_words.begin(), sorted_words.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });

    for (size_t i = 0; i < std::min(sorted_words.size(), size_t(5)); ++i) {
        stats.most_misspelled_words.push_back(sorted_words[i].first);
    }

    return stats;
}

const RaceResult* StatsManager::GetRaceById(const std::string& id) const {
    for (const auto& result : results_) {
        if (result.id == id) {
            return &result;
        }
    }
    return nullptr;
}

void StatsManager::SortResults() {
    std::sort(results_.begin(), results_.end(),
              [](const RaceResult& a, const RaceResult& b) {
                  return a.timestamp > b.timestamp;
              });
}

}  // namespace typeracer
