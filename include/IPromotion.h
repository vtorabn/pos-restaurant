#pragma once
// Strategy: mỗi chính sách khuyến mãi là một lớp con của IPromotion.
// HỢP ĐỒNG (LSP): 0 <= discount(order) <= order.subtotal(); hàm không đổi order (const).
#include <string>

#include "Money.h"
#include "Order.h"

namespace pos {

class IPromotion {
public:
    virtual ~IPromotion() = default;
    virtual const std::string& code() const noexcept = 0;
    virtual std::string describe() const = 0;
    virtual Money discount(const Order& order) const = 0;
};

// Giảm theo phần trăm tạm tính, làm tròn xuống. percent trong [1,100].
class PercentPromotion final : public IPromotion {
public:
    PercentPromotion(std::string code, int percent);
    const std::string& code() const noexcept override { return code_; }
    std::string describe() const override;
    Money discount(const Order& order) const override;

private:
    std::string code_;
    int percent_;
};

// Giảm số tiền cố định, chỉ khi tạm tính >= mức chi tối thiểu; không giảm quá tạm tính.
class FixedAmountPromotion final : public IPromotion {
public:
    FixedAmountPromotion(std::string code, Money amount, Money minSpend);
    const std::string& code() const noexcept override { return code_; }
    std::string describe() const override;
    Money discount(const Order& order) const override;

private:
    std::string code_;
    Money amount_;
    Money minSpend_;
};

// Mua N tặng 1 cho một món: mỗi (N+1) phần có 1 phần miễn phí (tính theo từng dòng).
class BuyNGetOnePromotion final : public IPromotion {
public:
    BuyNGetOnePromotion(std::string code, std::string itemId, int buyCount);  // buyCount trong [1,10]
    const std::string& code() const noexcept override { return code_; }
    std::string describe() const override;
    Money discount(const Order& order) const override;

private:
    std::string code_;
    std::string itemId_;
    int buyCount_;
};

}  // namespace pos
