#pragma once
// Menu: SỞ HỮU các MenuItem (vector<unique_ptr>) và tra cứu nhanh theo mã (unordered_map) - Bài 3, Bài 9.
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "MenuItem.h"

class Menu {
public:
    // Nhận quyền sở hữu. Mã trùng hoặc con trỏ rỗng -> InvalidDataException.
    const MenuItem& add(std::unique_ptr<MenuItem> item);
    const MenuItem* find(const std::string& id) const;  // nullptr nếu không có
    const MenuItem& get(const std::string& id) const;   // NotFoundException nếu không có
    std::size_t size() const { return items_.size(); }
    const std::vector<std::unique_ptr<MenuItem>>& items() const { return items_; }

    // Thu thập các món thỏa điều kiện (template + lambda, Bài 9).
    template <typename Predicate>
    std::vector<const MenuItem*> collectIf(Predicate pred) const {
        std::vector<const MenuItem*> result;
        for (const auto& item : items_) {
            if (pred(*item)) result.push_back(item.get());
        }
        return result;
    }

    std::vector<const MenuItem*> searchByName(const std::string& text) const;
    std::vector<const MenuItem*> filterByKind(ItemKind kind) const;
    std::vector<const MenuItem*> filterByPriceRange(Money low, Money high) const;  // low > high -> InvalidDataException
    std::vector<const MenuItem*> sortedByPrice(bool ascending = true) const;
    std::vector<const MenuItem*> sortedByName() const;

private:
    std::vector<std::unique_ptr<MenuItem>> items_;
    std::unordered_map<std::string, const MenuItem*> index_;
};
