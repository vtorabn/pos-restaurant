#include "StringUtil.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdio>

#include "Exceptions.h"

namespace pos::util {

std::string trim(std::string_view text) {
    const auto isSpace = [](unsigned char c) { return std::isspace(c) != 0; };
    while (!text.empty() && isSpace(static_cast<unsigned char>(text.front()))) text.remove_prefix(1);
    while (!text.empty() && isSpace(static_cast<unsigned char>(text.back()))) text.remove_suffix(1);
    return std::string(text);
}

std::vector<std::string> split(std::string_view text, char separator) {
    std::vector<std::string> parts;
    std::size_t start = 0;
    while (true) {
        const std::size_t pos = text.find(separator, start);
        if (pos == std::string_view::npos) {
            parts.emplace_back(text.substr(start));
            break;
        }
        parts.emplace_back(text.substr(start, pos - start));
        start = pos + 1;
    }
    return parts;
}

std::string toLowerAscii(std::string_view text) {
    std::string result(text);
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) {
        return (c < 128) ? static_cast<char>(std::tolower(c)) : static_cast<char>(c);
    });
    return result;
}

bool containsIgnoreCase(std::string_view haystack, std::string_view needle) {
    return toLowerAscii(haystack).find(toLowerAscii(needle)) != std::string::npos;
}

std::int64_t parseInt(std::string_view text, std::string_view fieldName) {
    const std::string trimmed = trim(text);
    std::int64_t value = 0;
    const char* first = trimmed.data();
    const char* last = first + trimmed.size();
    const auto [ptr, ec] = std::from_chars(first, last, value);
    if (trimmed.empty() || ec != std::errc{} || ptr != last) {
        throw InvalidDataException("trường '" + std::string(fieldName) + "' phải là số nguyên, nhận '" +
                                   trimmed + "'");
    }
    return value;
}

std::string padded(const std::string& prefix, int number, int width) {
    char buffer[32];
    std::snprintf(buffer, sizeof buffer, "%0*d", width, number);
    return prefix + buffer;
}

}  // namespace pos::util
