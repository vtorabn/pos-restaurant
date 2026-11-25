#include "test_utils.hpp"

int main() {
    Menu menu = makeMenu();
    check(menu.find("F01") != nullptr, "find tim thay ma mon ton tai");
    check(menu.find("NOPE") == nullptr, "find tra nullptr voi ma khong ton tai");

    bool caught = false;
    try {
        menu.get("NOPE");
    } catch (const NotFoundException&) {
        caught = true;
    } catch (const std::exception&) {
    }
    check(caught, "get nem NotFoundException khi khong co mon");

    caught = false;
    try {
        menu.add(std::make_unique<Food>("F01", "Trung ma", Money(1000), 0, 5,
                                        std::vector<IngredientRequirement>{}));
    } catch (const InvalidDataException&) {
        caught = true;
    } catch (const std::exception&) {
    }
    check(caught, "Menu tu choi ma mon bi trung");

    check(menu.searchByName("PHO").size() == 2, "search khong phan biet chu hoa va chu thuong");
    check(menu.filterByKind(ItemKind::Drink).size() == 2, "filter theo loai Drink");
    check(menu.filterByPriceRange(Money(20000), Money(60000)).size() == 3, "filter theo khoang gia");

    caught = false;
    try {
        menu.filterByPriceRange(Money(5), Money(1));
    } catch (const InvalidDataException&) {
        caught = true;
    } catch (const std::exception&) {
    }
    check(caught, "khoang gia nguoc bi tu choi");

    const auto byPrice = menu.sortedByPrice(false);
    check(!byPrice.empty() && byPrice.front()->id() == "C01" && byPrice.back()->id() == "D01",
          "sap xep gia theo thu tu giam dan");
    return finishTest("test_menu");
}
