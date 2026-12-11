#pragma once
#include <map>
#include <string>

// Kho nguyên liệu: tên -> số lượng tồn.
class Inventory {
    std::map<std::string, int> stock;
public:
    void add(const std::string& name, int qty);
    int get(const std::string& name) const;
    const std::map<std::string, int>& all() const { return stock; }
    void checkAvailable(const std::map<std::string, int>& recipe, int times = 1) const;
    // Trừ kho theo công thức. Thiếu bất kỳ nguyên liệu nào thì kho KHÔNG đổi.
    void consume(const std::map<std::string, int>& recipe, int times);
    void save(const std::string& path) const;
    void load(const std::string& path);
};
