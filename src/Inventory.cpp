#include "Inventory.h"

#include "Exceptions.h"
#include "StringUtil.h"

void Inventory::setStock(const std::string& name, int quantity) {
    if (trim(name).empty()) throw InvalidDataException("tên nguyên liệu rỗng");
    if (quantity < 0) throw InvalidDataException("tồn kho '" + name + "' không được âm");
    stock_[name] = quantity;
}

int Inventory::stock(const std::string& name) const {
    const auto it = stock_.find(name);
    if (it == stock_.end()) return 0;
    return it->second;
}

void Inventory::consume(const std::vector<IngredientRequirement>& requirements) {
    std::map<std::string, int> needed;  // gộp theo tên
    for (const auto& req : requirements) {
        if (req.quantity <= 0) throw InvalidDataException("yêu cầu nguyên liệu '" + req.name + "' phải > 0");
        needed[req.name] += req.quantity;
    }
    // Pha 1: chỉ kiểm tra, chưa đổi gì -> nếu ném lỗi thì kho còn nguyên.
    for (const auto& [name, qty] : needed) {
        const int have = stock(name);
        if (have < qty) throw OutOfIngredientException(name, qty, have);
    }
    // Pha 2: đã chắc đủ hàng nên chỉ còn phép trừ.
    for (const auto& [name, qty] : needed) stock_[name] -= qty;
}
