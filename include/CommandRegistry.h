#pragma once
// Bảng lệnh console: tên lệnh -> hàm xử lý. Các nhóm lệnh (MenuCommands, OrderCommands, KitchenCommands)
// tự đăng ký vào đây nên PosApp không chứa nghiệp vụ (SRP, OCP).
#include <functional>
#include <iosfwd>
#include <string>
#include <vector>

namespace pos {

class CommandRegistry {
public:
    using Handler = std::function<void(const std::vector<std::string>& args, std::ostream& out)>;

    // Trùng tên lệnh -> std::logic_error.
    void add(std::string name, std::string usage, std::string help, std::size_t minArgs, Handler handler);
    bool has(const std::string& name) const;
    // Tách dòng thành tên + tham số rồi chạy. Dòng trống: bỏ qua. Lệnh lạ -> NotFoundException,
    // thiếu tham số -> InvalidDataException (kèm cú pháp). Lỗi do handler ném được để nguyên cho tầng trên.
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

}  // namespace pos
