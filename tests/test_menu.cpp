// Unit test cho Menu (sở hữu món + truy vấn STL) và MenuItemFactory (Factory + đăng ký loại mới).
#include <cassert>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "Exceptions.h"
#include "Menu.h"
#include "MenuItemFactory.h"
#include "test_utils.hpp"

using namespace pos;

namespace {
// Lấy danh sách mã món từ danh sách con trỏ, để so sánh thứ tự cho dễ.
std::vector<std::string> idsOf(const std::vector<const MenuItem*>& items) {
    std::vector<std::string> result;
    for (const MenuItem* item : items) result.push_back(item->id());
    return result;
}
}  // namespace

// ---------- Menu ----------
void test_menu_add_find_get() {
    Menu menu = pos_test::buildSampleMenu();
    assert(menu.size() == 6);
    assert(menu.find("F01") != nullptr);
    assert(menu.find("ZZZ") == nullptr);
    assert(menu.get("D01").name() == "Tra da");
    try {
        menu.get("ZZZ");
        assert(false);
    } catch (const NotFoundException&) {
    }

    std::cout << "  [PASS] Test menu add, find, get\n";
}

void test_menu_rejects_duplicate_and_null() {
    Menu menu = pos_test::buildSampleMenu();
    const std::size_t before = menu.size();

    try {
        menu.add(std::make_unique<Food>("F01", "Trung ma", Money(1000), 0, 5, std::vector<IngredientRequirement>{}));
        assert(false);
    } catch (const DuplicateEntryException&) {
    }
    try {
        menu.add(nullptr);
        assert(false);
    } catch (const InvalidDataException&) {
    }
    assert(menu.size() == before);  // không đổi khi lỗi

    std::cout << "  [PASS] Test menu rejects duplicate and null\n";
}

void test_menu_search_by_name_case_insensitive() {
    const Menu menu = pos_test::buildSampleMenu();
    assert(idsOf(menu.searchByName("PHO")) == (std::vector<std::string>{"F01", "C01"}));
    assert(idsOf(menu.searchByName("tra")) == (std::vector<std::string>{"D01"}));
    assert(menu.searchByName("khong co mon nay").empty());
    assert(menu.searchByName("").size() == menu.size());  // chuỗi rỗng khớp tất cả

    std::cout << "  [PASS] Test menu search by name case insensitive\n";
}

void test_menu_filter_by_kind() {
    const Menu menu = pos_test::buildSampleMenu();
    assert(menu.filterByKind(ItemKind::Food).size() == 3);
    assert(menu.filterByKind(ItemKind::Drink).size() == 2);
    assert(menu.filterByKind(ItemKind::Combo).size() == 1);

    std::cout << "  [PASS] Test menu filter by kind\n";
}

void test_menu_filter_by_price_range() {
    const Menu menu = pos_test::buildSampleMenu();
    // Giá: D01 5.000, D02 30.000, F02 50.000, F01 55.000, C01 76.500, F03 90.000
    assert(idsOf(menu.filterByPriceRange(Money(30000), Money(55000))) ==
           (std::vector<std::string>{"F01", "F02", "D02"}));  // cả hai biên đều được tính
    assert(menu.filterByPriceRange(Money(1), Money(4999)).empty());
    assert(idsOf(menu.filterByPriceRange(Money(50000), Money(50000))) == (std::vector<std::string>{"F02"}));

    try {
        menu.filterByPriceRange(Money(10), Money(5));  // cận dưới > cận trên
        assert(false);
    } catch (const InvalidDataException&) {
    }

    std::cout << "  [PASS] Test menu filter by price range\n";
}

void test_menu_sorting() {
    const Menu menu = pos_test::buildSampleMenu();
    assert(idsOf(menu.sortedByPrice()) == (std::vector<std::string>{"D01", "D02", "F02", "F01", "C01", "F03"}));
    assert(idsOf(menu.sortedByPrice(false)) == (std::vector<std::string>{"F03", "C01", "F01", "F02", "D02", "D01"}));
    assert(idsOf(menu.sortedByName()) == (std::vector<std::string>{"F02", "D02", "C01", "F03", "F01", "D01"}));

    std::cout << "  [PASS] Test menu sorting\n";
}

void test_menu_collect_if_with_lambda() {
    const Menu menu = pos_test::buildSampleMenu();
    const auto cheap = menu.collectIf([](const MenuItem& item) { return item.price() < Money(30000); });
    assert(cheap.size() == 1);
    const auto none = menu.collectIf([](const MenuItem&) { return false; });
    assert(none.empty());

    std::cout << "  [PASS] Test menu collectIf with lambda\n";
}

void test_menu_is_movable_and_pointers_stay_valid() {
    Menu a = pos_test::buildSampleMenu();
    const MenuItem* p = a.find("F01");
    Menu b = std::move(a);
    assert(b.find("F01") == p);  // món nằm trên heap nên con trỏ không đổi sau khi di chuyển Menu

    std::cout << "  [PASS] Test menu is movable and pointers stay valid\n";
}

// ---------- MenuItemFactory ----------
void test_factory_creates_all_three_kinds() {
    const MenuItemFactory factory;
    const Menu menu = pos_test::buildSampleMenu();

    auto food = factory.create({"FOOD", "X1", "Mon", "30000", "2", "9", "bun:2;thit:1"}, menu);
    auto drink = factory.create({"drink", "X2", "Nuoc", "10000", "L", "", ""}, menu);
    auto combo = factory.create({"COMBO", "X3", "Cb", "", "20", "F01;D01", ""}, menu);

    assert(food->kind() == ItemKind::Food);
    assert(food->ingredients().size() == 2);
    assert(drink->kind() == ItemKind::Drink);
    assert(drink->price() == Money(20000));  // 10.000 + phụ phí L
    assert(combo->kind() == ItemKind::Combo);
    assert(combo->price() == Money(48000));  // (55.000 + 5.000) giảm 20%

    std::cout << "  [PASS] Test factory creates all three kinds\n";
}

void test_factory_rejects_bad_records() {
    const MenuItemFactory factory;
    const Menu menu = pos_test::buildSampleMenu();

    try { factory.create({"PIZZA", "X", "n", "1000", "", "", ""}, menu); assert(false); }
    catch (const InvalidDataException&) {}   // loại lạ
    try { factory.create({"FOOD", "X", "n", "abc", "0", "5", ""}, menu); assert(false); }
    catch (const InvalidDataException&) {}   // giá không phải số
    try { factory.create({"FOOD", "X", "n", "-5", "0", "5", ""}, menu); assert(false); }
    catch (const InvalidDataException&) {}   // giá âm
    try { factory.create({"FOOD", "X", "n", "1000", "9", "5", ""}, menu); assert(false); }
    catch (const InvalidDataException&) {}   // độ cay 9
    try { factory.create({"DRINK", "X", "n", "1000", "XL", "", ""}, menu); assert(false); }
    catch (const InvalidDataException&) {}   // cỡ sai
    try { factory.create({"FOOD", "X", "n", "1000", "0", "5", "bun"}, menu); assert(false); }
    catch (const InvalidDataException&) {}   // nguyên liệu sai dạng
    try { factory.create({"COMBO", "X", "n", "", "10", "F01;NOPE", ""}, menu); assert(false); }
    catch (const NotFoundException&) {}      // thành phần không có trong menu
    try { factory.create({"COMBO", "X", "n", "", "10", "C01", ""}, menu); assert(false); }
    catch (const InvalidDataException&) {}   // combo lồng combo

    std::cout << "  [PASS] Test factory rejects bad records\n";
}

// OCP: thêm loại món mới chỉ bằng cách đăng ký creator, không sửa mã của factory.
void test_factory_is_extensible_by_registration() {
    MenuItemFactory factory;
    const Menu menu = pos_test::buildSampleMenu();
    assert(!factory.knows("DESSERT"));

    factory.registerType("DESSERT", [](const MenuItemRecord& r, const Menu&) {
        return std::make_unique<Food>(r.id, r.name, Money::parse(r.priceText), 0, 3,
                                      std::vector<IngredientRequirement>{});
    });
    assert(factory.knows("dessert"));  // không phân biệt hoa/thường
    assert(factory.create({"DESSERT", "S1", "Che", "20000", "", "", ""}, menu)->price() == Money(20000));

    try {
        factory.registerType("DESSERT", [](const MenuItemRecord&, const Menu&) {
            return std::unique_ptr<MenuItem>{};
        });
        assert(false);
    } catch (const std::logic_error&) {  // đăng ký trùng là lỗi lập trình
    }

    std::cout << "  [PASS] Test factory is extensible by registration\n";
}

void test_parse_ingredients() {
    assert(parseIngredients("").empty());
    assert(parseIngredients("a:1;b c:2").size() == 2);

    try { parseIngredients("a:0"); assert(false); } catch (const InvalidDataException&) {}
    try { parseIngredients("a:x"); assert(false); } catch (const InvalidDataException&) {}
    try { parseIngredients("a"); assert(false); } catch (const InvalidDataException&) {}
    try { parseIngredients("a:1;"); assert(false); } catch (const InvalidDataException&) {}

    std::cout << "  [PASS] Test parse ingredients\n";
}

int main() {
    std::cout << "== test_menu\n";
    test_menu_add_find_get();
    test_menu_rejects_duplicate_and_null();
    test_menu_search_by_name_case_insensitive();
    test_menu_filter_by_kind();
    test_menu_filter_by_price_range();
    test_menu_sorting();
    test_menu_collect_if_with_lambda();
    test_menu_is_movable_and_pointers_stay_valid();
    test_factory_creates_all_three_kinds();
    test_factory_rejects_bad_records();
    test_factory_is_extensible_by_registration();
    test_parse_ingredients();
    std::cout << "  => TAT CA TEST MENU DAT\n";
    return 0;
}
