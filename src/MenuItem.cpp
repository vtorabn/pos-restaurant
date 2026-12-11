#include "MenuItem.h"
#include "Exceptions.h"
#include "Util.h"

static void checkPrice(Money p) {
    if (p.value() <= 0 || p.value() > 1000000000) throw InvalidInput("Giá món phải từ 1 đến 1.000.000.000đ");
}

MenuItem::MenuItem(const std::string& id, const std::string& name, Money price) : id{id}, name{name}, price{price} {
    checkText(id);
    checkText(name);
    checkPrice(price);
}
void MenuItem::addIngredient(const std::string& ingredient, int qty) {
    checkText(ingredient);
    if (qty <= 0 || qty > 1000000) throw InvalidInput("Số lượng nguyên liệu mỗi phần phải từ 1 đến 1.000.000");
    recipe[ingredient] += qty;
}

Food::Food(const std::string& id, const std::string& n, Money p) : MenuItem{id, n, p} {
    checkPrefix(id, 'F');
}

Drink::Drink(const std::string& id, const std::string& n, Money p, char size) : MenuItem{id, n, p}, size{size} {
    checkPrefix(id, 'D');
    if (size != 'S' && size != 'M' && size != 'L') throw InvalidInput("Cỡ đồ uống phải là S, M hoặc L");
}
Money Drink::unitPrice() const {
    long long extra = (size == 'M') ? 5000 : (size == 'L') ? 10000 : 0;
    return getPrice() + Money{extra};
}

Combo::Combo(const std::string& id, const std::string& n, Money p) : MenuItem{id, n, p} {
    checkPrefix(id, 'C');
}

std::unique_ptr<MenuItem> MenuItemFactory::create(const std::string& type, const std::string& id, const std::string& name,
                                                  Money price, const std::string& param) {
    if ((type == "food" || type == "combo") && param != "-")
        throw InvalidInput("Món ăn và Combo không có tham số phụ");
    if (type == "food") return std::make_unique<Food>(id, name, price);
    if (type == "drink") {
        if (param.size() != 1) throw InvalidInput("Cỡ đồ uống phải là 1 ký tự S/M/L");
        return std::make_unique<Drink>(id, name, price, param[0]);
    }
    if (type == "combo") return std::make_unique<Combo>(id, name, price);
    throw InvalidInput("Không có loại món: " + type);
}
