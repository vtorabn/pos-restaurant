#pragma once
#include <stdexcept>
#include <string>

// Cây ngoại lệ tự định nghĩa: mọi lỗi nghiệp vụ đều kế thừa PosException.
struct PosException : std::runtime_error {
    explicit PosException(const std::string& msg) : std::runtime_error{msg} {}
};
struct OutOfIngredient : PosException {
    explicit OutOfIngredient(const std::string& name) : PosException{"Hết nguyên liệu: " + name} {}
};
struct TableOccupied : PosException {
    explicit TableOccupied(const std::string& id) : PosException{"Bàn " + id + " đang có khách"} {}
};
struct InvalidInput : PosException { explicit InvalidInput(const std::string& m) : PosException{m} {} };
struct NotFound : PosException { explicit NotFound(const std::string& m) : PosException{m} {} };
struct FileError : PosException { explicit FileError(const std::string& m) : PosException{m} {} };
