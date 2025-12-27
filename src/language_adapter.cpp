#include "language_adapter.hpp"

#include <fstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

#include "arabic_adapter.hpp"
#include "english_adapter.hpp"

namespace typeracer {

std::vector<std::string> LanguageAdapter::LoadSentencesFromFile(
    const std::string& filepath) const {
    std::vector<std::string> sentences;

    std::ifstream file(filepath);
    if (!file.is_open()) {
        return sentences;
    }

    try {
        nlohmann::json json_data;
        file >> json_data;

        if (json_data.contains("sentences") && json_data["sentences"].is_array()) {
            for (const auto& sentence : json_data["sentences"]) {
                if (sentence.is_string()) {
                    sentences.push_back(sentence.get<std::string>());
                }
            }
        }
    } catch (const nlohmann::json::exception&) {
        // Return empty vector on parse error
    }

    return sentences;
}

std::unique_ptr<LanguageAdapter> CreateLanguageAdapter(
    const std::string& language_code) {
    if (language_code == "english") {
        return std::make_unique<EnglishAdapter>();
    } else if (language_code == "arabic") {
        return std::make_unique<ArabicAdapter>();
    }

    // Default to English if unknown language
    return std::make_unique<EnglishAdapter>();
}

std::vector<std::string> GetAvailableLanguages() {
    return {"english", "arabic"};
}

}  // namespace typeracer
