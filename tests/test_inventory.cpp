#include "test_utils.hpp"

int main() {
    Inventory inventory = makeInventory();
    bool caught = false;
    try {
        inventory.consume({{"bun", 2}, {"banh pho", 1}, {"thit bo", 99}});
    } catch (const OutOfIngredientException&) {
        caught = true;
    } catch (const std::exception&) {
    }
    check(caught, "kho nem loi khi thieu nguyen lieu");
    check(inventory.stock("bun") == 3 && inventory.stock("banh pho") == 10,
          "thieu mot nguyen lieu thi kho khong bi tru do");

    caught = false;
    try {
        inventory.consume({{"bun", 5}});
    } catch (const OutOfIngredientException& e) {
        caught = e.ingredient() == "bun" && e.required() == 5 && e.available() == 3;
    } catch (const std::exception&) {
    }
    check(caught, "ngoai le mang theo ten nguyen lieu va so luong can/con");

    inventory.consume({{"bun", 1}, {"bun", 1}});
    check(inventory.stock("bun") == 1, "yeu cau trung ten nguyen lieu duoc gop");
    return finishTest("test_inventory");
}
