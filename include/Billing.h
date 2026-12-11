#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Order.h"

// Strategy: chính sách khuyến mãi.
class DiscountPolicy {
public:
    virtual ~DiscountPolicy() = default;
    virtual Money discount(const Money& subtotal) const = 0;
    virtual std::string name() const = 0;
};
struct NoDiscount : DiscountPolicy {
    Money discount(const Money&) const override { return Money{}; }
    std::string name() const override { return "Không khuyến mãi"; }
};
class PercentDiscount : public DiscountPolicy {
    int percent;
    Money minBill;
public:
    explicit PercentDiscount(int p, Money minBill = Money{});
    Money discount(const Money& s) const override { return s > minBill ? Money{s.value() * percent / 100} : Money{}; }
    std::string name() const override;
};
class FixedDiscount : public DiscountPolicy {
    Money amount, minBill;
public:
    FixedDiscount(Money amount, Money minBill) : amount{amount}, minBill{minBill} {}
    Money discount(const Money& s) const override { return s >= minBill ? amount : Money{}; }
    std::string name() const override { return "Giảm " + amount.str() + " cho hóa đơn từ " + minBill.str(); }
};
struct PromoFactory {
    static std::vector<std::string> codes() { return {"NONE", "GIAM10", "VIP20", "GIAM50K"}; }
    static std::unique_ptr<DiscountPolicy> create(const std::string& code);
};

struct Bill {
    std::string id, tableId, promo;
    Money subtotal, discount, total;
    std::vector<OrderLine> lines;
};

class Billing {
    std::vector<Bill> bills_;
public:
    Bill build(const Order& order, const std::string& promoCode) const;
    Bill checkout(const Order& order, const std::string& promoCode);
    const std::vector<Bill>& all() const { return bills_; }
    void save(const std::string& path) const;
    void load(const std::string& path);
};
