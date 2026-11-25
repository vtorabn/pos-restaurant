#include "StringUtil.h"

#include <iomanip>
#include <sstream>

#include "Exceptions.h"

static bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

std::string trim(const std::string& text) {
    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end && isSpace(text[begin])) ++begin;
    while (end > begin && isSpace(text[end - 1])) --end;
    return text.substr(begin, end - begin);
}

std::vector<std::string> split(const std::string& text, char separator) {
    std::vector<std::string> parts;
    std::string current;
    for (char c : text) {
        if (c == separator) {
            parts.push_back(current);
            current.clear();
        } else {
            current += c;
        }
    }
    parts.push_back(current);  // phần cuối (có thể rỗng)
    return parts;
}

std::string toLower(const std::string& text) {
    std::string result = text;
    for (char& c : result) {
        if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
    }
    return result;
}

bool containsIgnoreCase(const std::string& haystack, const std::string& needle) {
    return toLower(haystack).find(toLower(needle)) != std::string::npos;
}

long long parseLong(const std::string& text, const std::string& fieldName) {
    const std::string t = trim(text);
    std::istringstream in(t);
    long long value = 0;
    char extra = 0;
    // đọc được số, và phía sau không còn ký tự thừa
    if (t.empty() || !(in >> value) || (in >> extra)) {
        throw InvalidDataException("trường '" + fieldName + "' phải là số nguyên, nhận '" + t + "'");
    }
    return value;
}

int parseInt(const std::string& text, const std::string& fieldName) {
    const long long value = parseLong(text, fieldName);
    if (value < -1000000000 || value > 1000000000) {
        throw InvalidDataException("trường '" + fieldName + "' ngoài miền cho phép");
    }
    return value;
}

std::string padded(const std::string& prefix, int number, int width) {
    std::ostringstream os;
    os << prefix << std::setfill('0') << std::setw(width) << number;
    return os.str();
}
