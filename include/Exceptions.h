#pragma once
// Cây ngoại lệ của hệ thống POS. Ném theo giá trị, bắt theo const&.
#include <cstddef>
#include <stdexcept>
#include <string>

namespace pos {

// Lớp gốc: bắt một chỗ là bắt được mọi lỗi nghiệp vụ của POS.
class PosException : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Thao tác trên order/bàn không hợp lệ (số lượng sai, trạng thái sai, thiếu điều kiện).
class InvalidOrderException : public PosException {
public:
    explicit InvalidOrderException(const std::string& detail)
        : PosException("Thao tác order không hợp lệ: " + detail) {}
};

// Mở bàn hoặc chuyển món sang bàn đang được sử dụng.
class TableOccupiedException : public PosException {
public:
    explicit TableOccupiedException(const std::string& tableId)
        : PosException("Bàn " + tableId + " đang được sử dụng") {}
};

// Không tìm thấy món / bàn / lệnh / khuyến mãi theo mã.
class NotFoundException : public PosException {
public:
    NotFoundException(const std::string& what, const std::string& id)
        : PosException("Không tìm thấy " + what + ": " + id) {}
};

// Mã bị trùng khi nạp hoặc thêm dữ liệu.
class DuplicateEntryException : public PosException {
public:
    DuplicateEntryException(const std::string& what, const std::string& id)
        : PosException("Trùng " + what + ": " + id) {}
};

// Thiếu nguyên liệu khi gửi bếp.
class OutOfIngredientException : public PosException {
public:
    OutOfIngredientException(const std::string& ingredient, int required, int available)
        : PosException("Thiếu nguyên liệu '" + ingredient + "': cần " + std::to_string(required) +
                       ", còn " + std::to_string(available)),
          ingredient_(ingredient), required_(required), available_(available) {}
    const std::string& ingredient() const noexcept { return ingredient_; }
    int required() const noexcept { return required_; }
    int available() const noexcept { return available_; }

private:
    std::string ingredient_;
    int required_;
    int available_;
};

// Mã/tham số khuyến mãi sai, hoặc khuyến mãi vi phạm hợp đồng (giảm quá tạm tính).
class InvalidPromotionException : public PosException {
public:
    explicit InvalidPromotionException(const std::string& detail)
        : PosException("Khuyến mãi không hợp lệ: " + detail) {}
};

// Giá trị dữ liệu đầu vào sai (số không hợp lệ, thuộc tính ngoài miền, loại món lạ...).
class InvalidDataException : public PosException {
public:
    explicit InvalidDataException(const std::string& detail)
        : PosException("Dữ liệu không hợp lệ: " + detail) {}
};

// Lỗi đọc/ghi file. line == 0 nghĩa là lỗi không gắn với dòng cụ thể.
class DataFileException : public PosException {
public:
    DataFileException(const std::string& path, std::size_t line, const std::string& detail)
        : PosException(path + (line ? ":" + std::to_string(line) : std::string{}) + ": " + detail),
          path_(path), line_(line) {}
    const std::string& path() const noexcept { return path_; }
    std::size_t line() const noexcept { return line_; }

private:
    std::string path_;
    std::size_t line_;
};

}  // namespace pos
