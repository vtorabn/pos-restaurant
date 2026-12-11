#include "Inventory.h"
#include "Exceptions.h"
#include "Util.h"

void Inventory::add(const std::string& name, int qty) {
    checkText(name);
    if (qty <= 0) throw InvalidInput("Số lượng nhập kho phải lớn hơn 0");
    if (qty > 1000000 - get(name)) throw InvalidInput("Tồn kho tối đa 1.000.000 cho mỗi nguyên liệu");
    stock[name] += qty;
}

int Inventory::get(const std::string& name) const {
    auto it = stock.find(name);
    return it == stock.end() ? 0 : it->second;
}

void Inventory::checkAvailable(const std::map<std::string, int>& recipe, int times) const {
    if (times <= 0) throw InvalidInput("Số lần sử dụng phải lớn hơn 0");
    for (const auto& [name, qty] : recipe) {
        if (qty <= 0) throw InvalidInput("Số lượng nguyên liệu phải lớn hơn 0");
        long long required = static_cast<long long>(qty) * times;
        if (get(name) < required) throw OutOfIngredient(name);
    }
}

void Inventory::consume(const std::map<std::string, int>& recipe, int times) {
    checkAvailable(recipe, times);  // kiểm tra toàn bộ trước khi trừ kho
    for (const auto& [name, qty] : recipe)
        stock[name] -= qty * times;
}

void Inventory::save(const std::string& path) const {
    std::ofstream out = openOut(path);
    for (const auto& [name, qty] : stock) out << name << ';' << qty << '\n';
    out.close();
    if (!out) throw FileError("Lỗi khi ghi file: " + path);
}

void Inventory::load(const std::string& path) {
    std::map<std::string, int> loaded;
    for (const auto& f : readCsv(path, 2)) {
        checkText(f[0]);
        int qty = parseNumber<int>(f[1]);
        if (qty < 0 || qty > 1000000) throw FileError("Tồn kho phải từ 0 đến 1.000.000: " + f[0]);
        if (loaded.count(f[0])) throw FileError("Nguyên liệu bị trùng: " + f[0]);
        loaded[f[0]] = qty;
    }
    stock.swap(loaded);
}
