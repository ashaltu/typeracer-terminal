#include "bot.hpp"

#include "constants.hpp"

namespace typeracer {

Bot::Bot(const std::string& name, const std::string& emoji)
    : name_(name),
      emoji_(emoji),
      base_cpm_(0.0),
      variance_(0.0),
      total_chars_(0),
      current_chars_(0),
      position_(0),
      finished_(false),
      rng_(std::random_device{}()),
      speed_variance_(0.0, 1.0) {
    GenerateBaseSpeed();
}

void Bot::GenerateBaseSpeed() {
    std::uniform_real_distribution<double> speed_dist(constants::kMinBotCPM,
                                                       constants::kMaxBotCPM);
    base_cpm_ = speed_dist(rng_);

    // Variance is proportional to base speed (faster bots have more variance)
    variance_ = base_cpm_ * 0.1;
}

void Bot::Initialize(int total_characters) {
    total_chars_ = total_characters;
    current_chars_ = 0;
    position_ = 0;
    finished_ = false;

    // Regenerate speed for new race to add variety
    GenerateBaseSpeed();
}

void Bot::Update(int64_t elapsed_ms) {
    if (finished_ || total_chars_ <= 0) {
        return;
    }

    // Calculate expected characters typed at this elapsed time with variance
    double current_cpm = base_cpm_ + (speed_variance_(rng_) * variance_);
    current_cpm = std::max(current_cpm, constants::kMinBotCPM * 0.8);  // Floor

    double minutes = static_cast<double>(elapsed_ms) / 60000.0;
    int expected_chars = static_cast<int>(current_cpm * minutes);

    // Smooth progression - don't jump ahead too quickly
    if (expected_chars > current_chars_) {
        current_chars_ = expected_chars;
    }

    // Check for finish
    if (current_chars_ >= total_chars_) {
        current_chars_ = total_chars_;
        finished_ = true;
    }
}

bool Bot::HasFinished() const {
    return finished_;
}

double Bot::GetProgress() const {
    if (total_chars_ <= 0) {
        return 0.0;
    }
    return static_cast<double>(current_chars_) / total_chars_;
}

double Bot::GetSpeed() const {
    return base_cpm_;
}

void Bot::SetPosition(int position) {
    position_ = position;
}

int Bot::GetPosition() const {
    return position_;
}

Racer Bot::GetRacer() const {
    Racer racer;
    racer.name = name_;
    racer.emoji = emoji_;
    racer.progress = GetProgress();
    racer.speed = GetSpeed();
    racer.position = position_;
    racer.is_player = false;
    racer.finished = finished_;
    return racer;
}

}  // namespace typeracer
