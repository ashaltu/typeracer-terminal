#include "arabic_adapter.hpp"

#include <algorithm>
#include <random>

#include "constants.hpp"
#include "utils.hpp"

namespace typeracer {

// Arabic diacritic marks (tashkeel/harakat)
const std::vector<char32_t> ArabicAdapter::kArabicDiacritics = {
    0x064B,  // Fathatan
    0x064C,  // Dammatan
    0x064D,  // Kasratan
    0x064E,  // Fatha
    0x064F,  // Damma
    0x0650,  // Kasra
    0x0651,  // Shadda
    0x0652,  // Sukun
    0x0653,  // Maddah
    0x0654,  // Hamza above
    0x0655,  // Hamza below
    0x0656,  // Subscript alef
    0x0657,  // Inverted damma
    0x0658,  // Mark noon ghunna
    0x0659,  // Zwarakay
    0x065A,  // Vowel sign small v above
    0x065B,  // Vowel sign inverted small v above
    0x065C,  // Vowel sign dot below
    0x065D,  // Reversed damma
    0x065E,  // Fatha with two dots
    0x065F,  // Wavy hamza below
    0x0670   // Superscript alef
};

ArabicAdapter::ArabicAdapter() {
    LoadSentences();
}

void ArabicAdapter::LoadSentences() {
    // Load from JSON files
    basic_sentences_ = LoadSentencesFromFile(
        constants::kLanguagesResourcePath + "arabic/basic.json");
    advanced_sentences_ = LoadSentencesFromFile(
        constants::kLanguagesResourcePath + "arabic/advanced.json");

    // Fallback sentences if files not found (without diacritics for basic)
    if (basic_sentences_.empty()) {
        basic_sentences_ = {
            "العلم نور والجهل ظلام",
            "من جد وجد ومن زرع حصد",
            "الصبر مفتاح الفرج",
            "القراءة غذاء العقل والروح",
            "الوقت كالسيف ان لم تقطعه قطعك",
            "طلب العلم فريضة على كل مسلم"
        };
    }

    // Fallback sentences with full diacritics for advanced
    if (advanced_sentences_.empty()) {
        advanced_sentences_ = {
            "الْعِلْمُ نُورٌ وَالْجَهْلُ ظَلَامٌ",
            "مَنْ جَدَّ وَجَدَ وَمَنْ زَرَعَ حَصَدَ",
            "الصَّبْرُ مِفْتَاحُ الْفَرَجِ",
            "الْقِرَاءَةُ غِذَاءُ الْعَقْلِ وَالرُّوحِ",
            "الْوَقْتُ كَالسَّيْفِ إِنْ لَمْ تَقْطَعْهُ قَطَعَكَ",
            "طَلَبُ الْعِلْمِ فَرِيضَةٌ عَلَى كُلِّ مُسْلِمٍ"
        };
    }
}

std::string ArabicAdapter::GetLanguageCode() const {
    return "arabic";
}

std::string ArabicAdapter::GetDisplayName() const {
    return "Arabic";
}

TextDirection ArabicAdapter::GetTextDirection() const {
    return TextDirection::kRightToLeft;
}

SpeedMetric ArabicAdapter::GetSpeedMetric() const {
    return SpeedMetric::kCPM;
}

std::string ArabicAdapter::GetSpeedUnit() const {
    return "CPM";
}

std::vector<std::string> ArabicAdapter::GetRaceSentences(GameMode mode,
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

double ArabicAdapter::CalculateSpeed(int characters,
                                     int64_t duration_ms) const {
    if (duration_ms <= 0) {
        return 0.0;
    }

    // CPM calculation: characters / minutes
    double minutes = static_cast<double>(duration_ms) / 60000.0;
    return static_cast<double>(characters) / minutes;
}

std::string ArabicAdapter::StripDiacritics(const std::string& text) const {
    std::u32string u32text = utils::Utf8ToUtf32(text);

    std::u32string result;
    result.reserve(u32text.size());

    for (char32_t ch : u32text) {
        bool is_diacritic = false;
        for (char32_t diacritic : kArabicDiacritics) {
            if (ch == diacritic) {
                is_diacritic = true;
                break;
            }
        }
        if (!is_diacritic) {
            result += ch;
        }
    }

    return utils::Utf32ToUtf8(result);
}

bool ArabicAdapter::HasDiacritics(const std::string& text) const {
    std::u32string u32text = utils::Utf8ToUtf32(text);

    for (char32_t ch : u32text) {
        for (char32_t diacritic : kArabicDiacritics) {
            if (ch == diacritic) {
                return true;
            }
        }
    }

    return false;
}

bool ArabicAdapter::ValidateChar(char32_t expected, char32_t typed) const {
    // Exact match for Arabic
    return expected == typed;
}

std::vector<std::string> ArabicAdapter::GetAllSentences(GameMode mode) const {
    return (mode == GameMode::kBasic) ? basic_sentences_ : advanced_sentences_;
}

}  // namespace typeracer
