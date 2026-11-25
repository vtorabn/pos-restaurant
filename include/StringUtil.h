#pragma once
// Hàm tiện ích xử lý chuỗi (Bài 8: istringstream, iomanip).
#include <string>
#include <vector>

std::string trim(const std::string& text);                               // bỏ khoảng trắng hai đầu
std::vector<std::string> split(const std::string& text, char separator);  // giữ cả trường rỗng: "a,,b" -> 3 phần tử
std::string toLower(const std::string& text);                             // chỉ đổi chữ ASCII A-Z
bool containsIgnoreCase(const std::string& haystack, const std::string& needle);

// Đọc số nguyên; sai định dạng hoặc ngoài miền -> InvalidDataException (kèm tên trường).
long long parseLong(const std::string& text, const std::string& fieldName);
int parseInt(const std::string& text, const std::string& fieldName);      // |giá trị| <= 1 tỷ

// Số thứ tự có đệm 0: padded("B", 7, 4) -> "B0007".
std::string padded(const std::string& prefix, int number, int width);
