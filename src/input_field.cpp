#include "input_field.hpp"

#include "constants.hpp"
#include "utils.hpp"

namespace typeracer {

InputField::InputField()
    : y_(0),
      x_(0),
      width_(80),
      height_(4),
      language_adapter_(nullptr),
      correct_chars_(0),
      total_attempts_(0),
      in_error_state_(false),
      current_word_index_(0) {}

void InputField::SetTargetText(const std::string& text) {
    target_text_ = text;
    target_u32_ = utils::Utf8ToUtf32(text);
    words_ = utils::SplitWords(text);
    Reset();
}

void InputField::SetBounds(int y, int x, int width, int height) {
    y_ = y;
    x_ = x;
    width_ = width;
    height_ = height;
}

void InputField::SetLanguageAdapter(LanguageAdapter* adapter) {
    language_adapter_ = adapter;
}

void InputField::Reset() {
    input_text_.clear();
    input_u32_.clear();
    correct_chars_ = 0;
    total_attempts_ = 0;
    in_error_state_ = false;
    misspelled_word_indices_.clear();
    current_word_index_ = 0;
}

bool InputField::ProcessInput(char32_t ch) {
    if (IsComplete()) {
        return false;
    }

    total_attempts_++;

    char32_t expected = GetExpectedChar();
    bool is_correct = false;

    if (language_adapter_) {
        is_correct = language_adapter_->ValidateChar(expected, ch);
    } else {
        is_correct = (expected == ch);
    }

    if (is_correct && !in_error_state_) {
        // Correct character, not in error state
        input_u32_ += ch;
        input_text_ = utils::Utf32ToUtf8(input_u32_);
        correct_chars_++;

        // Update word index based on position
        UpdateWordIndex();

        return true;
    } else {
        // Incorrect character or still in error state
        if (!in_error_state_) {
            in_error_state_ = true;
            MarkCurrentWordMisspelled();
        }
        return false;
    }
}

void InputField::ProcessBackspace() {
    if (in_error_state_) {
        // Clear error state, allow retry
        in_error_state_ = false;
    } else if (!input_u32_.empty()) {
        // Remove last character
        input_u32_.pop_back();
        input_text_ = utils::Utf32ToUtf8(input_u32_);
        correct_chars_--;
        UpdateWordIndex();
    }
}

void InputField::UpdateWordIndex() {
    // Count spaces in input to determine current word
    int space_count = 0;
    for (char32_t ch : input_u32_) {
        if (ch == ' ') {
            space_count++;
        }
    }
    current_word_index_ = space_count;
}

void InputField::MarkCurrentWordMisspelled() {
    if (current_word_index_ < static_cast<int>(words_.size())) {
        misspelled_word_indices_.insert(current_word_index_);
    }
}

bool InputField::IsComplete() const {
    return input_u32_.size() >= target_u32_.size();
}

int InputField::GetTotalChars() const {
    return static_cast<int>(target_u32_.size());
}

double InputField::GetProgress() const {
    if (target_u32_.empty()) {
        return 0.0;
    }
    return static_cast<double>(input_u32_.size()) / target_u32_.size();
}

double InputField::GetAccuracy() const {
    if (total_attempts_ == 0) {
        return 1.0;
    }
    return static_cast<double>(correct_chars_) / total_attempts_;
}

std::vector<std::string> InputField::GetMisspelledWords() const {
    std::vector<std::string> result;
    for (int idx : misspelled_word_indices_) {
        if (idx < static_cast<int>(words_.size())) {
            result.push_back(words_[idx]);
        }
    }
    return result;
}

char32_t InputField::GetExpectedChar() const {
    if (input_u32_.size() < target_u32_.size()) {
        return target_u32_[input_u32_.size()];
    }
    return 0;
}

void InputField::Render() {
    if (language_adapter_ &&
        language_adapter_->GetTextDirection() == TextDirection::kRightToLeft) {
        RenderRTL();
    } else {
        RenderLTR();
    }
}

void InputField::RenderLTR() {
    // Draw box
    mvaddch(y_, x_, ACS_ULCORNER);
    mvaddch(y_, x_ + width_ - 1, ACS_URCORNER);
    mvaddch(y_ + height_ - 1, x_, ACS_LLCORNER);
    mvaddch(y_ + height_ - 1, x_ + width_ - 1, ACS_LRCORNER);

    for (int i = 1; i < width_ - 1; ++i) {
        mvaddch(y_, x_ + i, ACS_HLINE);
        mvaddch(y_ + height_ - 1, x_ + i, ACS_HLINE);
    }

    for (int i = 1; i < height_ - 1; ++i) {
        mvaddch(y_ + i, x_, ACS_VLINE);
        mvaddch(y_ + i, x_ + width_ - 1, ACS_VLINE);
    }

    // Clear interior
    for (int row = 1; row < height_ - 1; ++row) {
        for (int col = 1; col < width_ - 1; ++col) {
            mvaddch(y_ + row, x_ + col, ' ');
        }
    }

    // Render target text on first line
    int text_y = y_ + 1;
    int text_x = x_ + 2;
    int max_width = width_ - 4;

    // Display target text with color coding
    int col = text_x;
    for (size_t i = 0; i < target_u32_.size() && col < x_ + width_ - 2; ++i) {
        std::string ch_str = utils::Utf8CharToString(target_u32_[i]);

        if (i < input_u32_.size()) {
            // Already typed - show as dim/correct
            attron(COLOR_PAIR(constants::kColorDimmed));
            mvprintw(text_y, col, "%s", ch_str.c_str());
            attroff(COLOR_PAIR(constants::kColorDimmed));
        } else if (i == input_u32_.size() && in_error_state_) {
            // Current position in error state - highlight red
            attron(COLOR_PAIR(constants::kColorError) | A_BOLD);
            mvprintw(text_y, col, "%s", ch_str.c_str());
            attroff(COLOR_PAIR(constants::kColorError) | A_BOLD);
        } else if (i == input_u32_.size()) {
            // Current position - highlight
            attron(COLOR_PAIR(constants::kColorHighlight) | A_UNDERLINE);
            mvprintw(text_y, col, "%s", ch_str.c_str());
            attroff(COLOR_PAIR(constants::kColorHighlight) | A_UNDERLINE);
        } else if (in_error_state_) {
            // After current position while in error - show red
            attron(COLOR_PAIR(constants::kColorError));
            mvprintw(text_y, col, "%s", ch_str.c_str());
            attroff(COLOR_PAIR(constants::kColorError));
        } else {
            // Not yet typed - normal
            mvprintw(text_y, col, "%s", ch_str.c_str());
        }

        col += utils::GetDisplayWidth(ch_str);
    }

    // Render input text on second line
    int input_y = y_ + 2;
    col = text_x;

    for (size_t i = 0; i < input_u32_.size() && col < x_ + width_ - 2; ++i) {
        std::string ch_str = utils::Utf8CharToString(input_u32_[i]);
        attron(COLOR_PAIR(constants::kColorSuccess));
        mvprintw(input_y, col, "%s", ch_str.c_str());
        attroff(COLOR_PAIR(constants::kColorSuccess));
        col += utils::GetDisplayWidth(ch_str);
    }

    // Show cursor position
    if (!IsComplete()) {
        mvaddch(input_y, col, '_');
    }
}

void InputField::RenderRTL() {
    // Draw box
    mvaddch(y_, x_, ACS_ULCORNER);
    mvaddch(y_, x_ + width_ - 1, ACS_URCORNER);
    mvaddch(y_ + height_ - 1, x_, ACS_LLCORNER);
    mvaddch(y_ + height_ - 1, x_ + width_ - 1, ACS_LRCORNER);

    for (int i = 1; i < width_ - 1; ++i) {
        mvaddch(y_, x_ + i, ACS_HLINE);
        mvaddch(y_ + height_ - 1, x_ + i, ACS_HLINE);
    }

    for (int i = 1; i < height_ - 1; ++i) {
        mvaddch(y_ + i, x_, ACS_VLINE);
        mvaddch(y_ + i, x_ + width_ - 1, ACS_VLINE);
    }

    // Clear interior
    for (int row = 1; row < height_ - 1; ++row) {
        for (int col = 1; col < width_ - 1; ++col) {
            mvaddch(y_ + row, x_ + col, ' ');
        }
    }

    // For RTL, we render from right to left
    int text_y = y_ + 1;
    int max_width = width_ - 4;

    // Calculate total display width of target text
    int total_width = utils::GetDisplayWidth(target_text_);
    int text_x = x_ + width_ - 3;  // Start from right side

    // Render target text from right to left
    for (size_t i = 0; i < target_u32_.size(); ++i) {
        std::string ch_str = utils::Utf8CharToString(target_u32_[i]);
        int ch_width = utils::GetDisplayWidth(ch_str);

        if (text_x - ch_width < x_ + 1) {
            break;  // Don't go past left border
        }

        text_x -= ch_width;

        if (i < input_u32_.size()) {
            attron(COLOR_PAIR(constants::kColorDimmed));
            mvprintw(text_y, text_x, "%s", ch_str.c_str());
            attroff(COLOR_PAIR(constants::kColorDimmed));
        } else if (i == input_u32_.size() && in_error_state_) {
            attron(COLOR_PAIR(constants::kColorError) | A_BOLD);
            mvprintw(text_y, text_x, "%s", ch_str.c_str());
            attroff(COLOR_PAIR(constants::kColorError) | A_BOLD);
        } else if (i == input_u32_.size()) {
            attron(COLOR_PAIR(constants::kColorHighlight) | A_UNDERLINE);
            mvprintw(text_y, text_x, "%s", ch_str.c_str());
            attroff(COLOR_PAIR(constants::kColorHighlight) | A_UNDERLINE);
        } else if (in_error_state_) {
            attron(COLOR_PAIR(constants::kColorError));
            mvprintw(text_y, text_x, "%s", ch_str.c_str());
            attroff(COLOR_PAIR(constants::kColorError));
        } else {
            mvprintw(text_y, text_x, "%s", ch_str.c_str());
        }
    }

    // Render input text on second line (RTL)
    int input_y = y_ + 2;
    text_x = x_ + width_ - 3;

    for (size_t i = 0; i < input_u32_.size(); ++i) {
        std::string ch_str = utils::Utf8CharToString(input_u32_[i]);
        int ch_width = utils::GetDisplayWidth(ch_str);

        if (text_x - ch_width < x_ + 1) {
            break;
        }

        text_x -= ch_width;
        attron(COLOR_PAIR(constants::kColorSuccess));
        mvprintw(input_y, text_x, "%s", ch_str.c_str());
        attroff(COLOR_PAIR(constants::kColorSuccess));
    }

    // Show cursor position (for RTL, cursor is to the left of typed text)
    if (!IsComplete()) {
        mvaddch(input_y, text_x - 1, '_');
    }
}

}  // namespace typeracer
