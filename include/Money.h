#pragma once
// Money: Lưu số nguyên, không lưu double vì tiền VN nguyên
// Giá trị >= 0, âm sẽ bị từ chối (ném ngoại lệ domain_error)
// Khi tính % (Ví dụ tax hoặc giảm giá) sẽ làm tròn đến 1 VND
#include <string>
#include <string_view>
#include <iosfwd>
#include <compare>
#include <cstdint>

using namespace std;

namespace pos
{
    class Money
    {
    public:
        constexpr Money() noexcept = default;
        explicit Money(int64_t vnd);
        static Money parse(string_view digits);

        constexpr int64_t vnd() const noexcept { return vnd_; }

        Money percentFloor(int percent) const;

        Money &operator+=(Money rhs);
        Money &operator-=(Money rhs);
        friend Money operator+(Money a, Money b) { return a += b; }
        friend Money operator-(Money a, Money b) { return a -= b; }
        friend Money operator*(Money a, int64_t factor) { return a.multiply(factor); }
        friend Money operator*(int64_t factor, Money a) { return a.multiply(factor); }

        auto operator<=>(const Money &) const = default;

        string toString() const;

    private:
        Money multiply(int64_t factor) const;
        int64_t vnd_ = 0;
    };
    ostream &operator<<(ostream &os, const Money &money);
}