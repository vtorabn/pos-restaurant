#pragma once
#include <iostream>
#include <string>

// Value type: số tiền (đồng). Nạp chồng toán tử để code đọc như toán học.
class Money {
    long long amount;
public:
    explicit Money(long long a = 0) : amount{a} {}
    long long value() const { return amount; }
    Money operator+(const Money& o) const { return Money{amount + o.amount}; }
    Money operator-(const Money& o) const { return Money{amount - o.amount}; }
    bool operator==(const Money& o) const { return amount == o.amount; }
    bool operator<(const Money& o) const { return amount < o.amount; }
    bool operator>(const Money& o) const { return amount > o.amount; }
    bool operator>=(const Money& o) const { return amount >= o.amount; }
    friend Money operator*(int k, const Money& m) { return Money{k * m.amount}; }
    std::string str() const {  // 1234567 -> "1.234.567đ"
        std::string digits = std::to_string(amount < 0 ? -amount : amount), out;
        for (std::size_t i = 0; i < digits.size(); ++i) {
            if (i > 0 && (digits.size() - i) % 3 == 0) out += '.';
            out += digits[i];
        }
        return (amount < 0 ? "-" : "") + out + "đ";
    }
    friend std::ostream& operator<<(std::ostream& os, const Money& m) { return os << m.str(); }
};
