#include "Inventory.h"

#include "Exceptions.h"
#include "StringUtil.h"

namespace pos {

void Inventory::setStock(const std::string& name, int quantity) {
    if (util::trim(name).empty()) throw InvalidDataException("tên nguyên liệu rỗng");
    if (quantity < 0) throw InvalidDataException("tồn kho '" + name + "' không được âm");
    stock_[name] = quantity;
}

int Inventory::stock(const std::string& name) const noexcept {
    const auto it = stock_.find(name);
    return it == stock_.end() ? 0 : it->second;
}

void Inventory::consume(const std::vector<IngredientRequirement>& requirements) {
    std::map<std::string, int> needed;  // gộp theo tên, thứ tự xác định
    for (const auto& req : requirements) {
        if (req.quantity <= 0) throw InvalidDataException("yêu cầu nguyên liệu '" + req.name + "' phải > 0");
        needed[req.name] += req.quantity;
    }
    // Pha 1: kiểm tra, chưa đổi gì.
    for (const auto& [name, qty] : needed) {
        const int have = stock(name);
        if (have < qty) throw OutOfIngredientException(name, qty, have);
    }
    // Pha 2: commit (các khóa đã được kiểm tra tồn tại, chỉ trừ số nguyên nên không ném).
    for (const auto& [name, qty] : needed) stock_.find(name)->second -= qty;
}

}  // namespace pos
