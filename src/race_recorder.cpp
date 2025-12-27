#include "race_recorder.hpp"

namespace typeracer {

RaceRecorder::RaceRecorder() : is_recording_(false) {}

void RaceRecorder::Start() {
    Clear();
    is_recording_ = true;
    start_time_ = std::chrono::steady_clock::now();
}

void RaceRecorder::Stop() {
    if (is_recording_) {
        end_time_ = std::chrono::steady_clock::now();
        is_recording_ = false;
    }
}

void RaceRecorder::RecordKeystroke(char32_t character, bool was_correct) {
    if (!is_recording_) {
        return;
    }

    auto now = std::chrono::steady_clock::now();
    int64_t timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                            now - start_time_)
                            .count();

    KeystrokeRecord record;
    record.character = character;
    record.timestamp_ms = timestamp;
    record.was_correct = was_correct;

    keystrokes_.push_back(record);
}

const std::vector<KeystrokeRecord>& RaceRecorder::GetKeystrokes() const {
    return keystrokes_;
}

void RaceRecorder::Clear() {
    keystrokes_.clear();
    is_recording_ = false;
}

int64_t RaceRecorder::GetDuration() const {
    if (keystrokes_.empty()) {
        return 0;
    }

    if (is_recording_) {
        auto now = std::chrono::steady_clock::now();
        return std::chrono::duration_cast<std::chrono::milliseconds>(
                   now - start_time_)
            .count();
    }

    return std::chrono::duration_cast<std::chrono::milliseconds>(
               end_time_ - start_time_)
        .count();
}

}  // namespace typeracer
