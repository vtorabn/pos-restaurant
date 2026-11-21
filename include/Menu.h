#pragma once
// Menu: SỞ HỮU các MenuItem (vector<unique_ptr>) và tra cứu nhanh theo mã (unordered_map).
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "MenuItem.h"

namespace pos {

class Menu {
public:
    // Nhận quyền sở hữu. Mã trùng -> DuplicateEntryException; con trỏ rỗng -> InvalidDataException.
    const MenuItem& add(std::unique_ptr<MenuItem> item);
    const MenuItem* find(const std::string& id) const noexcept;  // nullptr nếu không có
    const MenuItem& get(const std::string& id) const;            // NotFoundException nếu không có
    std::size_t size() const noexcept { return items_.size(); }
    const std::vector<std::unique_ptr<MenuItem>>& items() const noexcept { return items_; }

    // Thu thập các món thỏa vị từ (template để dùng lambda bất kỳ).
    template <typename Predicate>
    std::vector<const MenuItem*> collectIf(Predicate pred) const {
        std::vector<const MenuItem*> result;
        for (const auto& item : items_) {
            if (pred(*item)) result.push_back(item.get());
        }
        return result;
    }

    std::vector<const MenuItem*> searchByName(std::string_view text) const;
    std::vector<const MenuItem*> filterByKind(ItemKind kind) const;
    std::vector<const MenuItem*> filterByPriceRange(Money low, Money high) const;  // low > high -> InvalidDataException
    std::vector<const MenuItem*> sortedByPrice(bool ascending = true) const;
    std::vector<const MenuItem*> sortedByName() const;

private:
    std::vector<std::unique_ptr<MenuItem>> items_;
    std::unordered_map<std::string, const MenuItem*> index_;
};

}  // namespace pos
