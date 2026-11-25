#include "Menu.h"

#include <algorithm>

#include "Exceptions.h"
#include "StringUtil.h"

const MenuItem& Menu::add(std::unique_ptr<MenuItem> item) {
    if (!item) throw InvalidDataException("không thể thêm món rỗng vào thực đơn");
    if (index_.contains(item->id())) throw InvalidDataException("trùng mã món: " + item->id());
    const MenuItem* raw = item.get();
    items_.push_back(std::move(item));
    index_[raw->id()] = raw;
    return *raw;
}

const MenuItem* Menu::find(const std::string& id) const {
    const auto it = index_.find(id);
    if (it == index_.end()) return nullptr;
    return it->second;
}

const MenuItem& Menu::get(const std::string& id) const {
    const MenuItem* item = find(id);
    if (item == nullptr) throw NotFoundException("món", id);
    return *item;
}

std::vector<const MenuItem*> Menu::searchByName(const std::string& text) const {
    return collectIf([&](const MenuItem& item) { return containsIgnoreCase(item.name(), text); });
}

std::vector<const MenuItem*> Menu::filterByKind(ItemKind kind) const {
    return collectIf([kind](const MenuItem& item) { return item.kind() == kind; });
}

std::vector<const MenuItem*> Menu::filterByPriceRange(Money low, Money high) const {
    if (low > high) throw InvalidDataException("khoảng giá: cận dưới lớn hơn cận trên");
    return collectIf([&](const MenuItem& item) {
        const Money p = item.price();
        return p >= low && p <= high;
    });
}

std::vector<const MenuItem*> Menu::sortedByPrice(bool ascending) const {
    auto result = collectIf([](const MenuItem&) { return true; });  // lấy tất cả
    std::sort(result.begin(), result.end(), [ascending](const MenuItem* a, const MenuItem* b) {
        if (a->price() != b->price()) return ascending ? a->price() < b->price() : a->price() > b->price();
        return a->id() < b->id();  // cùng giá: theo mã để thứ tự luôn xác định
    });
    return result;
}

std::vector<const MenuItem*> Menu::sortedByName() const {
    auto result = collectIf([](const MenuItem&) { return true; });
    std::sort(result.begin(), result.end(), [](const MenuItem* a, const MenuItem* b) {
        if (a->name() != b->name()) return a->name() < b->name();
        return a->id() < b->id();
    });
    return result;
}
