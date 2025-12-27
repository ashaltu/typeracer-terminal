#ifndef TYPERACER_STATS_MANAGER_HPP
#define TYPERACER_STATS_MANAGER_HPP

#include <string>
#include <vector>

#include "types.hpp"

namespace typeracer {

// Aggregate stats for display
struct AggregateStats {
    double average_speed;
    double average_accuracy;
    int total_races;
    int total_chars_typed;
    double best_speed;
    double worst_speed;
    std::vector<std::string> most_misspelled_words;
};

class StatsManager {
 public:
    StatsManager();
    ~StatsManager() = default;

    // Load stats from file
    bool Load();

    // Save stats to file
    bool Save();

    // Add a new race result
    void AddRaceResult(const RaceResult& result);

    // Get all race results (sorted by date, newest first)
    std::vector<RaceResult> GetAllResults() const;

    // Get race results for a specific page
    std::vector<RaceResult> GetResultsPage(int page, int per_page) const;

    // Get total number of races
    int GetTotalRaces() const;

    // Get total number of pages
    int GetTotalPages(int per_page) const;

    // Get aggregate stats
    AggregateStats GetAggregateStats() const;

    // Get a specific race result by ID
    const RaceResult* GetRaceById(const std::string& id) const;

    // Get stats file path
    std::string GetStatsPath() const;

 private:
    std::vector<RaceResult> results_;
    std::string config_dir_;

    void EnsureConfigDir();
    void SortResults();
};

}  // namespace typeracer

#endif  // TYPERACER_STATS_MANAGER_HPP
