#include "test_utils.hpp"

int main() {
    Menu menu = makeMenu();
    check(menu.size() == 5, "menu mau co 5 mon");
    check(menu.get("D02").price() == Money(30000), "Drink co M cong phu phi 5.000");
    check(menu.get("C01").price() == Money(76500), "Combo tinh dung gia sau giam 10%");
    check(menu.get("C01").ingredients().size() == 3, "Combo gom nguyen lieu cua cac mon thanh phan");

    bool caught = false;
    try {
        Food invalid("F9", "Cay qua", Money(1000), 9, 5, {});
    } catch (const InvalidDataException&) {
        caught = true;
    } catch (const std::exception&) {
    }
    check(caught, "Food tu choi do cay ngoai mien");

    caught = false;
    try {
        Combo invalid("C9", "Combo long", std::vector<const MenuItem*>{menu.find("C01")}, 5);
    } catch (const InvalidDataException&) {
        caught = true;
    } catch (const std::exception&) {
    }
    check(caught, "Combo khong chap nhan combo long combo");

    int foods = 0;
    for (const auto& item : menu.items()) {
        if (item->describe().find("[Food ]") != std::string::npos) ++foods;
    }
    check(foods == 2, "describe duoc goi da hinh qua MenuItem");

    return finishTest("test_menuitem");
}
