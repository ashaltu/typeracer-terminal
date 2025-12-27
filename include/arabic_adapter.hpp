#ifndef TYPERACER_ARABIC_ADAPTER_HPP
#define TYPERACER_ARABIC_ADAPTER_HPP

#include <string>
#include <vector>

#include "language_adapter.hpp"

namespace typeracer {

class ArabicAdapter : public LanguageAdapter {
 public:
    ArabicAdapter();
    ~ArabicAdapter() override = default;

    std::string GetLanguageCode() const override;
    std::string GetDisplayName() const override;
    TextDirection GetTextDirection() const override;
    SpeedMetric GetSpeedMetric() const override;
    std::string GetSpeedUnit() const override;

    std::vector<std::string> GetRaceSentences(GameMode mode,
                                               int count) const override;
    double CalculateSpeed(int characters, int64_t duration_ms) const override;
    std::string StripDiacritics(const std::string& text) const override;
    bool HasDiacritics(const std::string& text) const override;
    bool ValidateChar(char32_t expected, char32_t typed) const override;
    std::vector<std::string> GetAllSentences(GameMode mode) const override;

 private:
    std::vector<std::string> basic_sentences_;
    std::vector<std::string> advanced_sentences_;

    void LoadSentences();

    // Arabic-specific diacritic marks (tashkeel)
    static const std::vector<char32_t> kArabicDiacritics;
};

}  // namespace typeracer

#endif  // TYPERACER_ARABIC_ADAPTER_HPP
