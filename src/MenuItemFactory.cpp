#include "MenuItemFactory.h"

#include <stdexcept>

#include "Exceptions.h"
#include "StringUtil.h"

namespace pos {

std::vector<IngredientRequirement> parseIngredients(const std::string& text) {
    std::vector<IngredientRequirement> result;
    if (util::trim(text).empty()) return result;
    for (const std::string& part : util::split(text, ';')) {
        const auto pieces = util::split(part, ':');
        if (pieces.size() != 2)
            throw InvalidDataException("nguyên liệu phải có dạng ten:so_luong, nhận '" + part +
                                       "'");
        const std::int64_t qty = util::parseInt(pieces[1], "số lượng nguyên liệu");
        if (qty <= 0 || qty > 1000000)
            throw InvalidDataException("số lượng nguyên liệu ngoài miền: " + pieces[1]);
        result.push_back({util::trim(pieces[0]), static_cast<int>(qty)});
    }
    return result;
}

namespace {

Money parsePrice(const std::string& text) {
    const std::int64_t value = util::parseInt(text, "giá");
    if (value <= 0) throw InvalidDataException("giá phải > 0, nhận " + text);
    return Money(value);
}

int parseSmallInt(const std::string& text, const char* field) {
    const std::int64_t v = util::parseInt(text, field);
    if (v < -1000000 || v > 1000000)
        throw InvalidDataException(std::string("giá trị ngoài miền ở trường ") + field);
    return static_cast<int>(v);
}

std::unique_ptr<MenuItem> makeFood(const MenuItemRecord& r, const Menu&) {
    return std::make_unique<Food>(
        r.id, r.name, parsePrice(r.priceText), parseSmallInt(r.attr1, "độ cay"),
        parseSmallInt(r.attr2, "thời gian chế biến"), parseIngredients(r.ingredientsText));
}

std::unique_ptr<MenuItem> makeDrink(const MenuItemRecord& r, const Menu&) {
    return std::make_unique<Drink>(r.id, r.name, parsePrice(r.priceText), parseDrinkSize(r.attr1),
                                   parseIngredients(r.ingredientsText));
}

std::unique_ptr<MenuItem> makeCombo(const MenuItemRecord& r, const Menu& menu) {
    std::vector<const MenuItem*> components;
    for (const std::string& rawId : util::split(r.attr2, ';')) {
        components.push_back(
            &menu.get(util::trim(rawId)));  // NotFoundException nếu thành phần chưa có
    }
    return std::make_unique<Combo>(r.id, r.name, std::move(components),
                                   parseSmallInt(r.attr1, "% giảm combo"));
}

}  // namespace

MenuItemFactory::MenuItemFactory() {
    registerType("FOOD", makeFood);
    registerType("DRINK", makeDrink);
    registerType("COMBO", makeCombo);
}

void MenuItemFactory::registerType(const std::string& type, Creator creator) {
    const std::string key = util::toLowerAscii(util::trim(type));
    if (key.empty() || !creator) throw std::logic_error("registerType: loại hoặc creator rỗng");
    if (!creators_.emplace(key, std::move(creator)).second) {
        throw std::logic_error("registerType: loại '" + type + "' đã được đăng ký");
    }
}

bool MenuItemFactory::knows(const std::string& type) const {
    return creators_.contains(util::toLowerAscii(util::trim(type)));
}

std::unique_ptr<MenuItem> MenuItemFactory::create(const MenuItemRecord& record,
                                                  const Menu& menu) const {
    const auto it = creators_.find(util::toLowerAscii(util::trim(record.type)));
    if (it == creators_.end())
        throw InvalidDataException("loại món không được hỗ trợ: '" + record.type + "'");
    return it->second(record, menu);
}

}  // namespace pos
