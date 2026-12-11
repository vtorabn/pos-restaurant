#pragma once
#include <string>
#include <vector>
#include "Order.h"

// Observer: Restaurant (subject) báo cho mọi observer khi order được gửi bếp.
class IOrderObserver {
public:
    virtual ~IOrderObserver() = default;
    virtual void onOrderSent(const Order& order, const std::vector<OrderLine>& newLines) = 0;
};

// Observer thứ hai: ghi nhật ký hoạt động.
class ActivityLog : public IOrderObserver {
    std::vector<std::string> entries_;
public:
    void add(const std::string& text) { entries_.push_back(text); }
    const std::vector<std::string>& entries() const { return entries_; }
    void onOrderSent(const Order& order, const std::vector<OrderLine>& newLines) override {
        add("Bàn " + order.getTableId() + " gửi bếp " + std::to_string(newLines.size()) + " dòng món");
    }
};
