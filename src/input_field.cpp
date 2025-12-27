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
    error_chars_.clear();
    misspelled_word_indices_.clear();
    current_word_index_ = 0;
}

bool InputField::ProcessInput(char32_t ch) {
    if (IsComplete()) {
        return false;
    }

    total_attempts_++;

    // If in error state, accumulate error characters
    if (in_error_state_) {
        error_chars_ += ch;
        return false;
    }

    char32_t expected = GetExpectedChar();
    bool is_correct = false;

    if (language_adapter_) {
        is_correct = language_adapter_->ValidateChar(expected, ch);
    } else {
        is_correct = (expected == ch);
    }

    if (is_correct) {
        // Correct character
        input_u32_ += ch;
        input_text_ = utils::Utf32ToUtf8(input_u32_);
        correct_chars_++;

        // Update word index based on position
        UpdateWordIndex();

        return true;
    } else {
        // Incorrect character - enter error state
        in_error_state_ = true;
        error_chars_ += ch;
        MarkCurrentWordMisspelled();
        return false;
    }
}

void InputField::ProcessBackspace() {
    if (in_error_state_) {
        // Remove one error character at a time
        if (!error_chars_.empty()) {
            error_chars_.pop_back();
        }
        // Only exit error state when all error chars are deleted
        if (error_chars_.empty()) {
            in_error_state_ = false;
        }
    } else if (!input_u32_.empty()) {
        // Remove last correct character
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

std::vector<std::pair<size_t, size_t>> InputField::CalculateWrappedLines(
    const std::u32string& text, int max_width) const {
    std::vector<std::pair<size_t, size_t>> lines;
    if (text.empty()) {
        return lines;
    }

    size_t line_start = 0;
    int current_width = 0;

    for (size_t i = 0; i < text.size(); ++i) {
        std::string ch_str = utils::Utf8CharToString(text[i]);
        int ch_width = utils::GetDisplayWidth(ch_str);

        if (current_width + ch_width > max_width && i > line_start) {
            // Need to wrap - look for last space to break at
            size_t break_pos = i;
            for (size_t j = i; j > line_start; --j) {
                if (text[j - 1] == ' ') {
                    break_pos = j;
                    break;
                }
            }
            lines.push_back({line_start, break_pos - line_start});
            line_start = break_pos;
            current_width = 0;
            // Recalculate width from new line start to current position
            for (size_t j = line_start; j <= i; ++j) {
                std::string c = utils::Utf8CharToString(text[j]);
                current_width += utils::GetDisplayWidth(c);
            }
        } else {
            current_width += ch_width;
        }
    }

    // Add remaining text
    if (line_start < text.size()) {
        lines.push_back({line_start, text.size() - line_start});
    }

    return lines;
}

int InputField::GetRequiredHeight() const {
    int max_width = width_ - 4;
    auto lines = CalculateWrappedLines(target_u32_, max_width);
    // Need lines for target text + lines for input text + 2 for borders + 1 separator
    int target_lines = std::max(1, static_cast<int>(lines.size()));
    return target_lines + 3;  // target lines + 1 input line + 2 borders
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

    int text_x = x_ + 2;
    int max_width = width_ - 4;

    // Calculate wrapped lines for target text
    auto wrapped_lines = CalculateWrappedLines(target_u32_, max_width);

    // Display target text with color coding and wrapping
    int row = 0;
    size_t char_index = 0;

    for (const auto& line : wrapped_lines) {
        if (row >= height_ - 3) break;  // Leave room for input line and border

        int text_y = y_ + 1 + row;
        int col = text_x;

        for (size_t i = 0; i < line.second && col < x_ + width_ - 2; ++i) {
            size_t idx = line.first + i;
            std::string ch_str = utils::Utf8CharToString(target_u32_[idx]);

            if (idx < input_u32_.size()) {
                // Already typed - show as dim/correct
                attron(COLOR_PAIR(constants::kColorDimmed));
                mvprintw(text_y, col, "%s", ch_str.c_str());
                attroff(COLOR_PAIR(constants::kColorDimmed));
            } else if (idx == input_u32_.size() && in_error_state_) {
                // Current position in error state - highlight red
                attron(COLOR_PAIR(constants::kColorError) | A_BOLD);
                mvprintw(text_y, col, "%s", ch_str.c_str());
                attroff(COLOR_PAIR(constants::kColorError) | A_BOLD);
            } else if (idx == input_u32_.size()) {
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
        row++;
    }

    // Render input text on the last available line before the border
    int input_y = y_ + height_ - 2;
    int col = text_x;

    // Render correct characters in green
    for (size_t i = 0; i < input_u32_.size() && col < x_ + width_ - 2; ++i) {
        std::string ch_str = utils::Utf8CharToString(input_u32_[i]);
        attron(COLOR_PAIR(constants::kColorSuccess));
        mvprintw(input_y, col, "%s", ch_str.c_str());
        attroff(COLOR_PAIR(constants::kColorSuccess));
        col += utils::GetDisplayWidth(ch_str);
    }

    // Render error characters in red
    for (size_t i = 0; i < error_chars_.size() && col < x_ + width_ - 2; ++i) {
        std::string ch_str = utils::Utf8CharToString(error_chars_[i]);
        attron(COLOR_PAIR(constants::kColorError) | A_BOLD);
        mvprintw(input_y, col, "%s", ch_str.c_str());
        attroff(COLOR_PAIR(constants::kColorError) | A_BOLD);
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

    int text_x = x_ + 2;
    int max_width = width_ - 4;

    // Calculate wrapped lines for target text
    auto wrapped_lines = CalculateWrappedLines(target_u32_, max_width);

    // Display target text with color coding and wrapping (right-aligned)
    int row = 0;

    for (const auto& line : wrapped_lines) {
        if (row >= height_ - 3) break;  // Leave room for input line and border

        int text_y = y_ + 1 + row;

        // Calculate line width for right-alignment
        int line_width = 0;
        for (size_t i = 0; i < line.second; ++i) {
            std::string ch_str = utils::Utf8CharToString(target_u32_[line.first + i]);
            line_width += utils::GetDisplayWidth(ch_str);
        }

        // Right-align this line
        int start_x = x_ + width_ - 3 - line_width;
        if (start_x < x_ + 2) {
            start_x = x_ + 2;
        }

        int col = start_x;

        for (size_t i = 0; i < line.second && col < x_ + width_ - 2; ++i) {
            size_t idx = line.first + i;
            std::string ch_str = utils::Utf8CharToString(target_u32_[idx]);

            if (idx < input_u32_.size()) {
                attron(COLOR_PAIR(constants::kColorDimmed));
                mvprintw(text_y, col, "%s", ch_str.c_str());
                attroff(COLOR_PAIR(constants::kColorDimmed));
            } else if (idx == input_u32_.size() && in_error_state_) {
                attron(COLOR_PAIR(constants::kColorError) | A_BOLD);
                mvprintw(text_y, col, "%s", ch_str.c_str());
                attroff(COLOR_PAIR(constants::kColorError) | A_BOLD);
            } else if (idx == input_u32_.size()) {
                attron(COLOR_PAIR(constants::kColorHighlight) | A_UNDERLINE);
                mvprintw(text_y, col, "%s", ch_str.c_str());
                attroff(COLOR_PAIR(constants::kColorHighlight) | A_UNDERLINE);
            } else if (in_error_state_) {
                attron(COLOR_PAIR(constants::kColorError));
                mvprintw(text_y, col, "%s", ch_str.c_str());
                attroff(COLOR_PAIR(constants::kColorError));
            } else {
                mvprintw(text_y, col, "%s", ch_str.c_str());
            }

            col += utils::GetDisplayWidth(ch_str);
        }
        row++;
    }

    // Render input text on the last available line before the border (right-aligned)
    int input_y = y_ + height_ - 2;

    // Calculate input width for right-alignment
    int input_width = utils::GetDisplayWidth(input_text_);
    int error_width = 0;
    for (size_t i = 0; i < error_chars_.size(); ++i) {
        error_width += utils::GetDisplayWidth(utils::Utf8CharToString(error_chars_[i]));
    }
    int total_input_width = input_width + error_width;

    int input_start_x = x_ + width_ - 3 - total_input_width;
    if (input_start_x < x_ + 2) {
        input_start_x = x_ + 2;
    }

    int col = input_start_x;

    // Render correct characters in green
    for (size_t i = 0; i < input_u32_.size() && col < x_ + width_ - 2; ++i) {
        std::string ch_str = utils::Utf8CharToString(input_u32_[i]);
        int ch_width = utils::GetDisplayWidth(ch_str);

        attron(COLOR_PAIR(constants::kColorSuccess));
        mvprintw(input_y, col, "%s", ch_str.c_str());
        attroff(COLOR_PAIR(constants::kColorSuccess));

        col += ch_width;
    }

    // Render error characters in red
    for (size_t i = 0; i < error_chars_.size() && col < x_ + width_ - 2; ++i) {
        std::string ch_str = utils::Utf8CharToString(error_chars_[i]);
        int ch_width = utils::GetDisplayWidth(ch_str);

        attron(COLOR_PAIR(constants::kColorError) | A_BOLD);
        mvprintw(input_y, col, "%s", ch_str.c_str());
        attroff(COLOR_PAIR(constants::kColorError) | A_BOLD);

        col += ch_width;
    }

    // Show cursor position (after the typed text)
    if (!IsComplete()) {
        mvaddch(input_y, col, '_');
    }
}

}  // namespace typeracer
