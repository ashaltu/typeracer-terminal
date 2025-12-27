#ifndef TYPERACER_INPUT_FIELD_HPP
#define TYPERACER_INPUT_FIELD_HPP

#include <ncurses.h>
#include <set>
#include <string>
#include <vector>

#include "language_adapter.hpp"
#include "types.hpp"

namespace typeracer {

class InputField {
 public:
    InputField();
    ~InputField() = default;

    // Set the target text to type
    void SetTargetText(const std::string& text);

    // Set field position and dimensions
    void SetBounds(int y, int x, int width, int height);

    // Set language adapter for character validation
    void SetLanguageAdapter(LanguageAdapter* adapter);

    // Process a character input, returns true if accepted
    bool ProcessInput(char32_t ch);

    // Process backspace
    void ProcessBackspace();

    // Reset the input field
    void Reset();

    // Check if input is complete
    bool IsComplete() const;

    // Get current input text
    const std::string& GetInputText() const { return input_text_; }

    // Get number of correct characters typed
    int GetCorrectChars() const { return correct_chars_; }

    // Get total characters to type
    int GetTotalChars() const;

    // Get current progress (0.0 to 1.0)
    double GetProgress() const;

    // Get accuracy (0.0 to 1.0)
    double GetAccuracy() const;

    // Get list of misspelled words
    std::vector<std::string> GetMisspelledWords() const;

    // Check if currently in error state
    bool IsInErrorState() const { return in_error_state_; }

    // Get expected next character
    char32_t GetExpectedChar() const;

    // Render the input field with target text and user input
    void Render();

    // Get required height for the input field based on text
    int GetRequiredHeight() const;

 private:
    // Render for LTR languages
    void RenderLTR();

    // Render for RTL languages
    void RenderRTL();

    // Mark current word as misspelled
    void MarkCurrentWordMisspelled();

    // Update current word index based on input position
    void UpdateWordIndex();

    // Calculate wrapped lines for a text
    std::vector<std::pair<size_t, size_t>> CalculateWrappedLines(
        const std::u32string& text, int max_width) const;

    std::string target_text_;
    std::string input_text_;
    std::u32string target_u32_;
    std::u32string input_u32_;

    int y_;
    int x_;
    int width_;
    int height_;

    LanguageAdapter* language_adapter_;

    int correct_chars_;
    int total_attempts_;
    bool in_error_state_;

    // Track error characters that need to be backspaced
    std::u32string error_chars_;

    // Track which words have been misspelled
    std::set<int> misspelled_word_indices_;

    // Current word index (for tracking misspellings)
    int current_word_index_;
    std::vector<std::string> words_;
};

}  // namespace typeracer

#endif  // TYPERACER_INPUT_FIELD_HPP
