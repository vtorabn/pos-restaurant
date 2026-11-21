// Unit test cho cây lớp MenuItem: Food / Drink / Combo (đa hình, hàm hủy ảo, bất biến).
#include <cassert>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "Exceptions.h"
#include "MenuItem.h"
#include "test_utils.hpp"

using namespace pos;

namespace {
// Lớp con "thăm dò": đếm số đối tượng còn sống để chứng minh hàm hủy ảo hoạt động.
struct Probe final : MenuItem {
    static inline int alive = 0;
    Probe() : MenuItem("P1", "probe") { ++alive; }
    ~Probe() override { --alive; }
    ItemKind kind() const override { return ItemKind::Food; }
    Money price() const override { return Money(1); }
    std::vector<IngredientRequirement> ingredients() const override { return {}; }
    std::string describe() const override { return "probe"; }
};
}  // namespace

void test_food_valid_and_boundaries() {
    const Food f("F1", "Pho", Money(55000), 3, 120, {{"bun", 1}});  // biên trên: cay 3, 120 phút
    assert(f.price() == Money(55000));
    assert(f.kind() == ItemKind::Food);
    assert(f.spiceLevel() == 3);
    assert(f.prepMinutes() == 120);

    const Food low("F2", "Cay 0", Money(1), 0, 1, {});  // biên dưới: cay 0, 1 phút
    assert(low.spiceLevel() == 0);

    std::cout << "  [PASS] Test food valid and boundaries\n";
}

void test_food_invalid_inputs() {
    try { Food("F", "x", Money(1000), 4, 5, {}); assert(false); } catch (const InvalidDataException&) {}     // cay 4
    try { Food("F", "x", Money(1000), -1, 5, {}); assert(false); } catch (const InvalidDataException&) {}    // cay -1
    try { Food("F", "x", Money(1000), 0, 0, {}); assert(false); } catch (const InvalidDataException&) {}     // 0 phút
    try { Food("F", "x", Money(1000), 0, 121, {}); assert(false); } catch (const InvalidDataException&) {}   // 121 phút
    try { Food("F", "x", Money(0), 0, 5, {}); assert(false); } catch (const InvalidDataException&) {}        // giá 0
    try { Food("F", "  ", Money(1000), 0, 5, {}); assert(false); } catch (const InvalidDataException&) {}    // tên rỗng
    try { Food("", "x", Money(1000), 0, 5, {}); assert(false); } catch (const InvalidDataException&) {}      // mã rỗng
    try { Food("F", "x", Money(1000), 0, 5, {{"bun", 0}}); assert(false); } catch (const InvalidDataException&) {}  // nguyên liệu <= 0
    try { Food("F", "x", Money(1000), 0, 5, {{" ", 1}}); assert(false); } catch (const InvalidDataException&) {}    // tên nguyên liệu rỗng

    std::cout << "  [PASS] Test food invalid inputs\n";
}

// Giá Drink = giá gốc + phụ phí theo cỡ (S:0, M:5.000, L:10.000).
void test_drink_size_surcharge() {
    assert(Drink("D", "x", Money(20000), DrinkSize::S, {}).price() == Money(20000));
    assert(Drink("D", "x", Money(20000), DrinkSize::M, {}).price() == Money(25000));
    assert(Drink("D", "x", Money(20000), DrinkSize::L, {}).price() == Money(30000));

    assert(parseDrinkSize(" m ") == DrinkSize::M);  // không phân biệt hoa/thường, bỏ khoảng trắng
    try {
        parseDrinkSize("XL");
        assert(false);
    } catch (const InvalidDataException&) {
    }

    std::cout << "  [PASS] Test drink size surcharge\n";
}

void test_combo_price_and_ingredients() {
    const Menu menu = pos_test::buildSampleMenu();
    const Combo& combo = dynamic_cast<const Combo&>(menu.get("C01"));
    // F01 55.000 + D02 (25.000 + phụ phí M 5.000) = 85.000; giảm 10% = 8.500 -> 76.500
    assert(combo.price() == Money(76500));
    assert(combo.discountPercent() == 10);
    assert(combo.components().size() == 2);

    const auto ing = combo.ingredients();
    assert(ing.size() == 4);  // banh pho, ca phe, sua, thit bo (gom theo thứ tự tên)
    assert(ing[0].name == "banh pho");

    std::cout << "  [PASS] Test combo price and ingredients\n";
}

void test_combo_rejects_invalid_structure() {
    const Menu menu = pos_test::buildSampleMenu();
    const MenuItem* f = &menu.get("F01");

    try { Combo("C", "x", {}, 10); assert(false); } catch (const InvalidDataException&) {}                   // rỗng
    try { Combo("C", "x", {f}, 51); assert(false); } catch (const InvalidDataException&) {}                  // > 50%
    try { Combo("C", "x", {f}, -1); assert(false); } catch (const InvalidDataException&) {}                  // âm
    try { Combo("C", "x", {nullptr}, 10); assert(false); } catch (const InvalidDataException&) {}            // con trỏ rỗng
    try { Combo("C", "x", {&menu.get("C01")}, 10); assert(false); } catch (const InvalidDataException&) {}   // combo lồng combo

    Combo c0("C", "x", {f}, 0);    // biên 0%
    Combo c50("C", "x", {f}, 50);  // biên 50%
    assert(c0.price() == f->price());
    assert(c50.price() == Money(27500));

    std::cout << "  [PASS] Test combo rejects invalid structure\n";
}

// Gọi hàm ảo qua con trỏ lớp cơ sở (đa hình).
void test_polymorphic_dispatch() {
    std::vector<std::unique_ptr<MenuItem>> items;
    items.push_back(std::make_unique<Food>("F1", "Pho", Money(55000), 0, 8, std::vector<IngredientRequirement>{}));
    items.push_back(std::make_unique<Drink>("D1", "Tra", Money(5000), DrinkSize::L, std::vector<IngredientRequirement>{}));

    assert(items[0]->kind() == ItemKind::Food);
    assert(items[1]->kind() == ItemKind::Drink);
    assert(items[0]->describe().find("[Food ]") != std::string::npos);
    assert(items[1]->describe().find("[Drink]") != std::string::npos);
    assert(items[1]->price() == Money(15000));  // Drink::price() được gọi ảo qua MenuItem*

    std::cout << "  [PASS] Test polymorphic dispatch\n";
}

// Xóa qua unique_ptr<MenuItem> vẫn gọi ~Probe nhờ hàm hủy ảo.
void test_virtual_destructor() {
    assert(Probe::alive == 0);
    {
        std::vector<std::unique_ptr<MenuItem>> items;
        items.push_back(std::make_unique<Probe>());
        items.push_back(std::make_unique<Probe>());
        assert(Probe::alive == 2);
    }
    assert(Probe::alive == 0);  // cả hai đã bị hủy đúng

    std::cout << "  [PASS] Test virtual destructor\n";
}

int main() {
    std::cout << "== test_menuitem\n";
    test_food_valid_and_boundaries();
    test_food_invalid_inputs();
    test_drink_size_surcharge();
    test_combo_price_and_ingredients();
    test_combo_rejects_invalid_structure();
    test_polymorphic_dispatch();
    test_virtual_destructor();
    std::cout << "  => TAT CA TEST MENUITEM DAT\n";
    return 0;
}
