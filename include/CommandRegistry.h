#pragma once
// Bảng lệnh console: tên lệnh -> hàm xử lý (std::function + lambda, Bài 9).
// Các nhóm lệnh (MenuCommands, OrderCommands, KitchenCommands) tự đăng ký vào đây nên PosApp không chứa nghiệp vụ.
#include <functional>
#include <iostream>
#include <string>
#include <vector>

class CommandRegistry {
public:
    using Handler = std::function<void(const std::vector<std::string>& args, std::ostream& out)>;

    // Trùng tên lệnh -> std::logic_error (lỗi lập trình).
    void add(const std::string& name, const std::string& usage, const std::string& help, std::size_t minArgs,
             Handler handler);
    bool has(const std::string& name) const;
    // Tách dòng thành tên + tham số rồi chạy. Dòng trống: bỏ qua. Lệnh lạ -> NotFoundException,
    // thiếu tham số -> InvalidDataException (kèm cú pháp). Lỗi do handler ném được để nguyên cho tầng trên bắt.
    void execute(const std::string& line, std::ostream& out) const;
    void printHelp(std::ostream& out) const;

private:
    struct Entry {
        std::string name, usage, help;
        std::size_t minArgs;
        Handler handler;
    };
    std::vector<Entry> entries_;  // giữ thứ tự đăng ký để in help ổn định
};
