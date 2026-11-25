#pragma once
// Money: value type tiền VND, lưu bằng số nguyên (không dùng số thực để tránh sai số) - Bài 4.
// Bất biến: giá trị luôn >= 0. Phép trừ ra số âm bị từ chối (std::invalid_argument).
// Quy tắc làm tròn: phần trăm luôn làm tròn XUỐNG tới 1 VND (percentFloor).
#include <iostream>
#include <string>

class Money {
public:
    Money() = default;
    explicit Money(long long vnd);        // vnd < 0 -> std::invalid_argument

    long long vnd() const { return vnd_; }
    Money percentFloor(int percent) const;  // floor(vnd * percent / 100), 0 <= percent <= 100

    Money& operator+=(const Money& rhs);
    Money& operator-=(const Money& rhs);    // kết quả âm -> std::invalid_argument
    friend Money operator+(Money a, const Money& b) { a += b; return a; }
    friend Money operator-(Money a, const Money& b) { a -= b; return a; }
    friend Money operator*(const Money& a, int factor);
    friend Money operator*(int factor, const Money& a) { return a * factor; }

    bool operator==(const Money&) const = default;
    auto operator<=>(const Money&) const = default;  // sinh ra <, <=, >, >=

    std::string toString() const;           // "55.000 VND"

private:
    long long vnd_ = 0;
};

std::ostream& operator<<(std::ostream& os, const Money& money);
