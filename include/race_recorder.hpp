#ifndef TYPERACER_RACE_RECORDER_HPP
#define TYPERACER_RACE_RECORDER_HPP

#include <chrono>
#include <vector>

#include "types.hpp"

namespace typeracer {

class RaceRecorder {
 public:
    RaceRecorder();
    ~RaceRecorder() = default;

    // Start recording
    void Start();

    // Stop recording
    void Stop();

    // Record a keystroke
    void RecordKeystroke(char32_t character, bool was_correct);

    // Get all recorded keystrokes
    const std::vector<KeystrokeRecord>& GetKeystrokes() const;

    // Clear all recordings
    void Clear();

    // Check if recording
    bool IsRecording() const { return is_recording_; }

    // Get race duration in milliseconds
    int64_t GetDuration() const;

 private:
    bool is_recording_;
    std::chrono::steady_clock::time_point start_time_;
    std::chrono::steady_clock::time_point end_time_;
    std::vector<KeystrokeRecord> keystrokes_;
};

}  // namespace typeracer

#endif  // TYPERACER_RACE_RECORDER_HPP
