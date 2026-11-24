#pragma once
// Factory dựng MenuItem từ bản ghi văn bản. Dùng BẢNG ĐĂNG KÝ (type -> creator):
// thêm loại món mới = đăng ký một creator, không sửa mã của factory (OCP).
#include <functional>
#include <map>
#include <memory>
#include <string>

#include "Menu.h"
#include "MenuItem.h"

namespace pos {

// Bản ghi thô (mọi trường còn là chuỗi, chưa kiểm tra).
struct MenuItemRecord {
    std::string type;  // FOOD | DRINK | COMBO (không phân biệt hoa/thường)
    std::string id;
    std::string name;
    std::string priceText;        // FOOD/DRINK: giá VND; COMBO: để trống (giá tính từ thành phần)
    std::string attr1;            // FOOD: độ cay | DRINK: cỡ S/M/L | COMBO: % giảm
    std::string attr2;            // FOOD: phút chế biến | COMBO: danh sách mã món "F01;D02"
    std::string ingredientsText;  // "ten:so_luong;ten:so_luong"
};

class MenuItemFactory {
   public:
    using Creator = std::function<std::unique_ptr<MenuItem>(const MenuItemRecord&, const Menu&)>;

    MenuItemFactory();  // đăng ký sẵn FOOD, DRINK, COMBO

    // Đăng ký loại mới; trùng loại -> std::logic_error (lỗi lập trình, không phải lỗi dữ liệu).
    void registerType(const std::string& type, Creator creator);
    bool knows(const std::string& type) const;

    // Loại lạ -> InvalidDataException. Combo cần các món thành phần đã có trong `menu`.
    std::unique_ptr<MenuItem> create(const MenuItemRecord& record, const Menu& menu) const;

   private:
    std::map<std::string, Creator> creators_;
};

// "thit bo:1;hanh:2" -> danh sách nguyên liệu; chuỗi rỗng -> danh sách rỗng.
std::vector<IngredientRequirement> parseIngredients(const std::string& text);

}  // namespace pos
