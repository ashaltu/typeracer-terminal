#include "utils.hpp"

#include <chrono>
#include <codecvt>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <locale>
#include <random>
#include <sstream>
#include <sys/stat.h>

namespace typeracer {
namespace utils {

std::string ExpandPath(const std::string& path) {
    if (path.empty() || path[0] != '~') {
        return path;
    }

    const char* home = std::getenv("HOME");
    if (home == nullptr) {
        return path;
    }

    return std::string(home) + path.substr(1);
}

bool EnsureDirectoryExists(const std::string& path) {
    std::string expanded = ExpandPath(path);
    struct stat st;

    if (stat(expanded.c_str(), &st) == 0) {
        return S_ISDIR(st.st_mode);
    }

    // Create directory with parents
    std::string current;
    std::istringstream iss(expanded);
    std::string token;

    while (std::getline(iss, token, '/')) {
        current += token + "/";
        if (current.length() > 1) {
            mkdir(current.c_str(), 0755);
        }
    }

    return stat(expanded.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

std::string GetCurrentDateTime() {
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    std::tm* tm_now = std::localtime(&time_t_now);

    std::ostringstream oss;
    oss << std::put_time(tm_now, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

int64_t GetCurrentTimestampMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::system_clock::now().time_since_epoch())
        .count();
}

std::string GenerateId() {
    static std::random_device rd;
    static std::mt19937_64 gen(rd());
    static std::uniform_int_distribution<uint64_t> dis;

    std::ostringstream oss;
    oss << std::hex << dis(gen);
    return oss.str();
}

size_t Utf8Length(const std::string& str) {
    size_t length = 0;
    for (size_t i = 0; i < str.size();) {
        unsigned char c = str[i];
        if ((c & 0x80) == 0) {
            i += 1;
        } else if ((c & 0xE0) == 0xC0) {
            i += 2;
        } else if ((c & 0xF0) == 0xE0) {
            i += 3;
        } else if ((c & 0xF8) == 0xF0) {
            i += 4;
        } else {
            i += 1;  // Invalid UTF-8, skip byte
        }
        ++length;
    }
    return length;
}

std::string Utf8Substr(const std::string& str, size_t start, size_t length) {
    size_t byte_start = 0;
    size_t char_count = 0;

    // Find byte position of start
    for (size_t i = 0; i < str.size() && char_count < start;) {
        unsigned char c = str[i];
        if ((c & 0x80) == 0) {
            i += 1;
        } else if ((c & 0xE0) == 0xC0) {
            i += 2;
        } else if ((c & 0xF0) == 0xE0) {
            i += 3;
        } else if ((c & 0xF8) == 0xF0) {
            i += 4;
        } else {
            i += 1;
        }
        ++char_count;
        byte_start = i;
    }

    // Find byte position of end
    size_t byte_end = byte_start;
    char_count = 0;
    for (size_t i = byte_start; i < str.size() && char_count < length;) {
        unsigned char c = str[i];
        if ((c & 0x80) == 0) {
            i += 1;
        } else if ((c & 0xE0) == 0xC0) {
            i += 2;
        } else if ((c & 0xF0) == 0xE0) {
            i += 3;
        } else if ((c & 0xF8) == 0xF0) {
            i += 4;
        } else {
            i += 1;
        }
        ++char_count;
        byte_end = i;
    }

    return str.substr(byte_start, byte_end - byte_start);
}

char32_t Utf8CharAt(const std::string& str, size_t index) {
    std::u32string u32str = Utf8ToUtf32(str);
    if (index < u32str.size()) {
        return u32str[index];
    }
    return 0;
}

std::string Utf8CharToString(char32_t ch) {
    std::string result;
    if (ch < 0x80) {
        result += static_cast<char>(ch);
    } else if (ch < 0x800) {
        result += static_cast<char>(0xC0 | (ch >> 6));
        result += static_cast<char>(0x80 | (ch & 0x3F));
    } else if (ch < 0x10000) {
        result += static_cast<char>(0xE0 | (ch >> 12));
        result += static_cast<char>(0x80 | ((ch >> 6) & 0x3F));
        result += static_cast<char>(0x80 | (ch & 0x3F));
    } else {
        result += static_cast<char>(0xF0 | (ch >> 18));
        result += static_cast<char>(0x80 | ((ch >> 12) & 0x3F));
        result += static_cast<char>(0x80 | ((ch >> 6) & 0x3F));
        result += static_cast<char>(0x80 | (ch & 0x3F));
    }
    return result;
}

std::u32string Utf8ToUtf32(const std::string& str) {
    std::u32string result;
    for (size_t i = 0; i < str.size();) {
        char32_t ch = 0;
        unsigned char c = str[i];

        if ((c & 0x80) == 0) {
            ch = c;
            i += 1;
        } else if ((c & 0xE0) == 0xC0) {
            ch = (c & 0x1F) << 6;
            if (i + 1 < str.size()) {
                ch |= (str[i + 1] & 0x3F);
            }
            i += 2;
        } else if ((c & 0xF0) == 0xE0) {
            ch = (c & 0x0F) << 12;
            if (i + 1 < str.size()) {
                ch |= (str[i + 1] & 0x3F) << 6;
            }
            if (i + 2 < str.size()) {
                ch |= (str[i + 2] & 0x3F);
            }
            i += 3;
        } else if ((c & 0xF8) == 0xF0) {
            ch = (c & 0x07) << 18;
            if (i + 1 < str.size()) {
                ch |= (str[i + 1] & 0x3F) << 12;
            }
            if (i + 2 < str.size()) {
                ch |= (str[i + 2] & 0x3F) << 6;
            }
            if (i + 3 < str.size()) {
                ch |= (str[i + 3] & 0x3F);
            }
            i += 4;
        } else {
            i += 1;  // Invalid UTF-8
            continue;
        }
        result += ch;
    }
    return result;
}

std::string Utf32ToUtf8(const std::u32string& str) {
    std::string result;
    for (char32_t ch : str) {
        result += Utf8CharToString(ch);
    }
    return result;
}

std::vector<std::string> SplitWords(const std::string& text) {
    std::vector<std::string> words;
    std::string current_word;

    std::u32string u32text = Utf8ToUtf32(text);

    for (char32_t ch : u32text) {
        if (ch == ' ' || ch == '\t' || ch == '\n') {
            if (!current_word.empty()) {
                words.push_back(current_word);
                current_word.clear();
            }
        } else {
            current_word += Utf8CharToString(ch);
        }
    }

    if (!current_word.empty()) {
        words.push_back(current_word);
    }

    return words;
}

std::string GetOrdinalSuffix(int number) {
    if (number <= 0) {
        return std::to_string(number);
    }

    std::string suffix;
    int last_two_digits = number % 100;
    int last_digit = number % 10;

    if (last_two_digits >= 11 && last_two_digits <= 13) {
        suffix = "th";
    } else if (last_digit == 1) {
        suffix = "st";
    } else if (last_digit == 2) {
        suffix = "nd";
    } else if (last_digit == 3) {
        suffix = "rd";
    } else {
        suffix = "th";
    }

    return std::to_string(number) + suffix;
}

std::string FormatDuration(int64_t duration_ms) {
    int64_t seconds = duration_ms / 1000;
    int64_t minutes = seconds / 60;
    seconds %= 60;

    std::ostringstream oss;
    if (minutes > 0) {
        oss << minutes << "m ";
    }
    oss << seconds << "s";

    return oss.str();
}

int GetDisplayWidth(const std::string& str) {
    int width = 0;
    std::u32string u32str = Utf8ToUtf32(str);

    for (char32_t ch : u32str) {
        // Emojis and wide characters typically display as 2 columns
        if (ch >= 0x1F300 && ch <= 0x1F9FF) {
            width += 2;  // Emoji ranges
        } else if (ch >= 0x2600 && ch <= 0x26FF) {
            width += 2;  // Misc symbols
        } else if (ch >= 0x2700 && ch <= 0x27BF) {
            width += 2;  // Dingbats
        } else if (ch >= 0x0600 && ch <= 0x06FF) {
            width += 1;  // Arabic
        } else if (ch >= 0x3000 && ch <= 0x9FFF) {
            width += 2;  // CJK
        } else if (ch >= 0xFE00 && ch <= 0xFE0F) {
            width += 0;  // Variation selectors
        } else if (ch >= 0x200D) {
            width += 0;  // Zero-width joiner
        } else {
            width += 1;
        }
    }

    return width;
}

}  // namespace utils
}  // namespace typeracer
