#pragma once
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "Exceptions.h"

using Row = std::vector<std::string>;

inline Row split(const std::string& s, char sep) {
    Row parts;
    std::size_t start = 0, pos;
    while ((pos = s.find(sep, start)) != std::string::npos) {
        parts.push_back(s.substr(start, pos - start));
        start = pos + 1;
    }
    parts.push_back(s.substr(start));
    return parts;
}

template <typename T>
T parseNumber(const std::string& s) {
    std::istringstream iss{s};
    T v{};
    if (!(iss >> v)) throw FileError("Giá trị số không hợp lệ: '" + s + "'");
    iss >> std::ws;
    if (!iss.eof()) throw FileError("Giá trị số không hợp lệ: '" + s + "'");
    return v;
}

// Mã có dạng <chữ cái><số 2 chữ số>: T01 (bàn), F01 (món ăn), D01 (đồ uống), C01 (combo), O01 (order), B01 (hóa đơn).
inline std::string makeCode(const std::string& prefix, int n) {
    std::string num = std::to_string(n);
    return prefix + (num.size() < 2 ? "0" : "") + num;
}
inline void checkPrefix(const std::string& id, char prefix) {
    if (id.size() != 3 || id[0] != prefix || id[1] < '0' || id[1] > '9' || id[2] < '0' || id[2] > '9')
        throw InvalidInput("Mã '" + id + "' phải có dạng " + std::string(1, prefix) + "01");
}

// Chặn ký tự làm hỏng định dạng file CSV của chương trình.
inline void checkText(const std::string& s) {
    if (s.empty() || s.find_first_of(";:|,=") != std::string::npos)
        throw InvalidInput("Tên không được rỗng hoặc chứa ký tự ; : | , =");
}

inline std::vector<Row> readCsv(const std::string& path, std::size_t cols) {
    std::ifstream in{path};  // RAII: tự đóng file khi ra khỏi hàm (kể cả khi có ngoại lệ)
    if (!in) throw FileError("Không mở được file: " + path);
    std::vector<Row> rows;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (rows.empty() && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);  // bỏ BOM do Excel/Notepad thêm
        if (line.empty()) continue;
        Row r = split(line, ';');
        if (r.size() != cols) throw FileError("Dòng sai định dạng trong " + path + ": " + line);
        rows.push_back(r);
    }
    if (in.bad()) throw FileError("Lỗi khi đọc file: " + path);
    return rows;
}

inline std::ofstream openOut(const std::string& path) {
    std::ofstream out{path};
    if (!out) throw FileError("Không ghi được file: " + path);
    return out;
}

// Căn lề theo số ký tự hiển thị (không phải số byte) để bảng tiếng Việt thẳng cột.
inline std::string pad(const std::string& s, int width) {
    int len = 0;
    for (unsigned char c : s) if ((c & 0xC0) != 0x80) ++len;
    return s + std::string(len < width ? width - len : 0, ' ');
}
