#include "english_adapter.hpp"

#include <algorithm>
#include <random>

#include "constants.hpp"

namespace typeracer {

EnglishAdapter::EnglishAdapter() {
    LoadSentences();
}

void EnglishAdapter::LoadSentences() {
    // Load from JSON files
    basic_sentences_ = LoadSentencesFromFile(
        constants::kLanguagesResourcePath + "english/basic.json");
    advanced_sentences_ = LoadSentencesFromFile(
        constants::kLanguagesResourcePath + "english/advanced.json");

    // Fallback sentences if files not found
    if (basic_sentences_.empty()) {
        basic_sentences_ = {
            "The quick brown fox jumps over the lazy dog.",
            "A journey of a thousand miles begins with a single step.",
            "To be or not to be that is the question.",
            "All that glitters is not gold.",
            "The early bird catches the worm.",
            "Actions speak louder than words."
        };
    }

    if (advanced_sentences_.empty()) {
        advanced_sentences_ = {
            "The implementation of sophisticated algorithms requires careful consideration of computational complexity and memory constraints.",
            "Philosophical discourse often explores the intricate relationship between consciousness, perception, and objective reality.",
            "The juxtaposition of traditional methodologies with contemporary innovations creates unprecedented opportunities for advancement.",
            "Entrepreneurial endeavors necessitate meticulous strategic planning and unwavering perseverance through adversity.",
            "The symbiotic relationship between technological progress and societal transformation continues to reshape human civilization.",
            "Quantum mechanics fundamentally challenges our intuitive understanding of determinism and causality in the physical universe."
        };
    }
}

std::string EnglishAdapter::GetLanguageCode() const {
    return "english";
}

std::string EnglishAdapter::GetDisplayName() const {
    return "English";
}

TextDirection EnglishAdapter::GetTextDirection() const {
    return TextDirection::kLeftToRight;
}

SpeedMetric EnglishAdapter::GetSpeedMetric() const {
    return SpeedMetric::kWPM;
}

std::string EnglishAdapter::GetSpeedUnit() const {
    return "WPM";
}

std::vector<std::string> EnglishAdapter::GetRaceSentences(GameMode mode,
                                                          int count) const {
    const auto& source = (mode == GameMode::kBasic) ? basic_sentences_
                                                     : advanced_sentences_;

    std::vector<std::string> result;
    if (source.empty()) {
        return result;
    }

    // Create a shuffled copy of indices
    std::vector<size_t> indices(source.size());
    for (size_t i = 0; i < indices.size(); ++i) {
        indices[i] = i;
    }

    std::random_device rd;
    std::mt19937 gen(rd());
    std::shuffle(indices.begin(), indices.end(), gen);

    // Select requested number of sentences
    int select_count = std::min(count, static_cast<int>(source.size()));
    for (int i = 0; i < select_count; ++i) {
        result.push_back(source[indices[i]]);
    }

    return result;
}

double EnglishAdapter::CalculateSpeed(int characters,
                                      int64_t duration_ms) const {
    if (duration_ms <= 0) {
        return 0.0;
    }

    // WPM calculation: (characters / 5) / (minutes)
    // Standard word length is 5 characters
    double words = static_cast<double>(characters) / 5.0;
    double minutes = static_cast<double>(duration_ms) / 60000.0;

    return words / minutes;
}

std::string EnglishAdapter::StripDiacritics(const std::string& text) const {
    // English doesn't typically have diacritics that need stripping
    // for basic/advanced mode distinction
    return text;
}

bool EnglishAdapter::HasDiacritics(const std::string& text) const {
    // English text typically doesn't have diacritics
    return false;
}

bool EnglishAdapter::ValidateChar(char32_t expected, char32_t typed) const {
    // Simple exact match for English
    return expected == typed;
}

std::vector<std::string> EnglishAdapter::GetAllSentences(GameMode mode) const {
    return (mode == GameMode::kBasic) ? basic_sentences_ : advanced_sentences_;
}

}  // namespace typeracer
