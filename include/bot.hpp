#ifndef TYPERACER_BOT_HPP
#define TYPERACER_BOT_HPP

#include <random>
#include <string>

#include "types.hpp"

namespace typeracer {

class Bot {
 public:
    Bot(const std::string& name, const std::string& emoji);
    ~Bot() = default;

    // Initialize bot for a new race with given text length
    void Initialize(int total_characters);

    // Update bot progress based on elapsed time
    void Update(int64_t elapsed_ms);

    // Check if bot has finished
    bool HasFinished() const;

    // Get current progress (0.0 to 1.0)
    double GetProgress() const;

    // Get current speed (CPM)
    double GetSpeed() const;

    // Set finish position
    void SetPosition(int position);

    // Get finish position
    int GetPosition() const;

    // Get racer struct for display
    Racer GetRacer() const;

    // Get bot name
    const std::string& GetName() const { return name_; }

    // Get bot emoji
    const std::string& GetEmoji() const { return emoji_; }

 private:
    std::string name_;
    std::string emoji_;

    double base_cpm_;      // Base characters per minute
    double variance_;      // Speed variance for natural feel
    int total_chars_;
    int current_chars_;
    int position_;
    bool finished_;

    std::mt19937 rng_;
    std::normal_distribution<double> speed_variance_;

    // Generate random base speed
    void GenerateBaseSpeed();
};

}  // namespace typeracer

#endif  // TYPERACER_BOT_HPP
