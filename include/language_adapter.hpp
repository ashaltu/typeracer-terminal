#ifndef TYPERACER_LANGUAGE_ADAPTER_HPP
#define TYPERACER_LANGUAGE_ADAPTER_HPP

#include <memory>
#include <string>
#include <vector>

#include "types.hpp"

namespace typeracer {

// Abstract base class for language adapters
class LanguageAdapter {
 public:
    virtual ~LanguageAdapter() = default;

    // Get language code (e.g., "english", "arabic")
    virtual std::string GetLanguageCode() const = 0;

    // Get display name (e.g., "English", "Arabic")
    virtual std::string GetDisplayName() const = 0;

    // Get text direction
    virtual TextDirection GetTextDirection() const = 0;

    // Get speed metric type
    virtual SpeedMetric GetSpeedMetric() const = 0;

    // Get speed unit string for display
    virtual std::string GetSpeedUnit() const = 0;

    // Get race sentences for the given mode
    virtual std::vector<std::string> GetRaceSentences(GameMode mode,
                                                       int count) const = 0;

    // Calculate speed from characters and time
    virtual double CalculateSpeed(int characters,
                                  int64_t duration_ms) const = 0;

    // Strip diacritics for basic mode (returns original if not applicable)
    virtual std::string StripDiacritics(const std::string& text) const = 0;

    // Check if a character has diacritics
    virtual bool HasDiacritics(const std::string& text) const = 0;

    // Validate character match (handles special cases per language)
    virtual bool ValidateChar(char32_t expected, char32_t typed) const = 0;

    // Get all available sentences for a mode (for display in settings, etc.)
    virtual std::vector<std::string> GetAllSentences(GameMode mode) const = 0;

 protected:
    // Helper to load sentences from JSON file
    std::vector<std::string> LoadSentencesFromFile(
        const std::string& filepath) const;
};

// Factory function to create language adapter by code
std::unique_ptr<LanguageAdapter> CreateLanguageAdapter(
    const std::string& language_code);

// Get list of available language codes
std::vector<std::string> GetAvailableLanguages();

}  // namespace typeracer

#endif  // TYPERACER_LANGUAGE_ADAPTER_HPP
