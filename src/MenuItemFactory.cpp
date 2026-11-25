#include "MenuItemFactory.h"

#include "Exceptions.h"
#include "StringUtil.h"

std::vector<IngredientRequirement> parseIngredients(const std::string& text) {
    std::vector<IngredientRequirement> result;
    if (trim(text).empty()) return result;
    for (const std::string& part : split(text, ';')) {
        const std::vector<std::string> pieces = split(part, ':');
        if (pieces.size() != 2) throw InvalidDataException("nguyên liệu phải có dạng ten:so_luong, nhận '" + part + "'");
        const int qty = parseInt(pieces[1], "số lượng nguyên liệu");
        if (qty <= 0 || qty > 1000000) throw InvalidDataException("số lượng nguyên liệu ngoài miền: " + pieces[1]);
        result.push_back({trim(pieces[0]), qty});
    }
    return result;
}

static Money parsePrice(const std::string& text) {
    const long long value = parseLong(text, "giá");
    if (value <= 0) throw InvalidDataException("giá phải > 0, nhận " + text);
    return Money(value);
}

static std::unique_ptr<MenuItem> makeFood(const MenuItemRecord& r) {
    return std::make_unique<Food>(r.id, r.name, parsePrice(r.priceText), parseInt(r.attr1, "độ cay"),
                                  parseInt(r.attr2, "thời gian chế biến"), parseIngredients(r.ingredientsText));
}

static std::unique_ptr<MenuItem> makeDrink(const MenuItemRecord& r) {
    return std::make_unique<Drink>(r.id, r.name, parsePrice(r.priceText), parseDrinkSize(r.attr1),
                                   parseIngredients(r.ingredientsText));
}

static std::unique_ptr<MenuItem> makeCombo(const MenuItemRecord& r, const Menu& menu) {
    std::vector<const MenuItem*> components;
    for (const std::string& rawId : split(r.attr2, ';')) {
        components.push_back(&menu.get(trim(rawId)));  // NotFoundException nếu thành phần chưa có
    }
    return std::make_unique<Combo>(r.id, r.name, components, parseInt(r.attr1, "% giảm combo"));
}

std::unique_ptr<MenuItem> MenuItemFactory::create(const MenuItemRecord& record, const Menu& menu) {
    const std::string type = toLower(trim(record.type));
    if (type == "food") return makeFood(record);
    if (type == "drink") return makeDrink(record);
    if (type == "combo") return makeCombo(record, menu);
    throw InvalidDataException("loại món không được hỗ trợ: '" + record.type + "'");
}
