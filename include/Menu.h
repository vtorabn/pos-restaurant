#pragma once
#include <memory>
#include <string>
#include <vector>
#include "MenuItem.h"

// Quản lý danh sách món. Sở hữu các món qua unique_ptr (container đa hình).
class Menu {
    std::vector<std::unique_ptr<MenuItem>> items;
public:
    const MenuItem* find(const std::string& id) const;
    const MenuItem& get(const std::string& id) const;
    std::vector<const MenuItem*> list() const;
    std::vector<const MenuItem*> search(const std::string& keyword) const;
    std::vector<const MenuItem*> sortedByPrice() const;
    void load(const std::string& path);
};
