#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace pos::util {

// Hàm cắt các ký tự trống thừa
std::string trim(std::string_view text);

// Tách theo ký tự, giữ cả rỗng( "a,,b" -> 3 phần tử)
std::vector<std::string> split(std::string_view text, char seperator);
std::string toLowerAscii(std::string_view text);
// Tìm chuỗi con không phân biệt upper/lower case
bool containsIgnoreCase(std::string_view haystack, std::string_view needle);
// Đọc số nguyên có dấu; ném InvalidDataException kèm tên nếu sai
std::int64_t parseInt(std::string_view text, std::string_view fieldName);
// Số thứ tự có đệm 0: padded("B", 7, 4) >"B0007"
std::string padded(const std::string& prefix, int number, int width);

}  // namespace pos::util