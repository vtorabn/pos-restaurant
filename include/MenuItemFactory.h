#pragma once
// Factory (Bài 10): dựng MenuItem từ một bản ghi văn bản (một dòng của menu.csv).
// Nơi gọi chỉ giữ unique_ptr<MenuItem>, không biết lớp con cụ thể (DIP).
// Thêm loại món mới = viết lớp con MenuItem + thêm một nhánh `if` trong create().
#include <memory>
#include <string>
#include <vector>

#include "Menu.h"
#include "MenuItem.h"

// Bản ghi thô (mọi trường còn là chuỗi, chưa kiểm tra).
struct MenuItemRecord {
    std::string type;             // FOOD | DRINK | COMBO (không phân biệt hoa/thường)
    std::string id;
    std::string name;
    std::string priceText;        // FOOD/DRINK: giá VND; COMBO: để trống (giá tính từ thành phần)
    std::string attr1;            // FOOD: độ cay | DRINK: cỡ S/M/L | COMBO: % giảm
    std::string attr2;            // FOOD: phút chế biến | COMBO: danh sách mã món "F01;D02"
    std::string ingredientsText;  // "ten:so_luong;ten:so_luong"
};

class MenuItemFactory {
public:
    // Loại lạ hoặc dữ liệu sai -> InvalidDataException. Combo cần các món thành phần đã có trong `menu`.
    static std::unique_ptr<MenuItem> create(const MenuItemRecord& record, const Menu& menu);
};

// "thit bo:1;hanh:2" -> danh sách nguyên liệu; chuỗi rỗng -> danh sách rỗng.
std::vector<IngredientRequirement> parseIngredients(const std::string& text);
