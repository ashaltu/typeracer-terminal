#ifndef TYPERACER_UTILS_HPP
#define TYPERACER_UTILS_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace typeracer {
namespace utils {

// Get expanded path (replaces ~ with home directory)
std::string ExpandPath(const std::string& path);

// Ensure directory exists, create if not
bool EnsureDirectoryExists(const std::string& path);

// Get current timestamp as formatted string
std::string GetCurrentDateTime();

// Get current unix timestamp in milliseconds
int64_t GetCurrentTimestampMs();

// Generate a unique ID
std::string GenerateId();

// UTF-8 string utilities
size_t Utf8Length(const std::string& str);
std::string Utf8Substr(const std::string& str, size_t start, size_t length);
char32_t Utf8CharAt(const std::string& str, size_t index);
std::string Utf8CharToString(char32_t ch);

// Convert UTF-8 string to UTF-32 for processing
std::u32string Utf8ToUtf32(const std::string& str);
std::string Utf32ToUtf8(const std::u32string& str);

// Split string into words
std::vector<std::string> SplitWords(const std::string& text);

// Get ordinal suffix (1st, 2nd, 3rd, etc.)
std::string GetOrdinalSuffix(int number);

// Format duration in milliseconds to readable string
std::string FormatDuration(int64_t duration_ms);

// Clamp value to range
template <typename T>
T Clamp(T value, T min, T max) {
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

// Get display width of a string (accounting for wide characters and emojis)
int GetDisplayWidth(const std::string& str);

}  // namespace utils
}  // namespace typeracer

#endif  // TYPERACER_UTILS_HPP
