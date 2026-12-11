#pragma once
#include <map>
#include <memory>
#include <string>
#include "Money.h"

// Lớp cơ sở trừu tượng của thực đơn: Food / Drink / Combo.
class MenuItem {
    std::string id;
    std::string name;
    Money price;
    std::map<std::string, int> recipe;  // nguyên liệu -> số lượng cho 1 phần
public:
    MenuItem(const std::string& id, const std::string& name, Money price);
    virtual ~MenuItem() = default;
    const std::string& getId() const { return id; }
    const std::string& getName() const { return name; }
    Money getPrice() const { return price; }
    const std::map<std::string, int>& getRecipe() const { return recipe; }
    void addIngredient(const std::string& ingredient, int qty);
    virtual Money unitPrice() const { return price; }  // giá bán thực tế (đa hình)
    virtual std::string detail() const = 0;             // mô tả hiển thị
};

class Food : public MenuItem {
public:
    Food(const std::string& id, const std::string& n, Money p);
    std::string detail() const override { return "Món ăn"; }
};

class Drink : public MenuItem {
    char size;  // S giá gốc, M +5.000đ, L +10.000đ
public:
    Drink(const std::string& id, const std::string& n, Money p, char size);
    Money unitPrice() const override;
    std::string detail() const override { return "Đồ uống, cỡ " + std::string(1, size); }
};

class Combo : public MenuItem {
public:
    Combo(const std::string& id, const std::string& n, Money p);
    std::string detail() const override { return "Combo - giá bán theo gói"; }
};

// Factory: nơi duy nhất biết các lớp món cụ thể (OCP: thêm loại mới chỉ sửa ở đây).
class MenuItemFactory {
public:
    static std::unique_ptr<MenuItem> create(const std::string& type, const std::string& id, const std::string& name,
                                            Money price, const std::string& param);
};
