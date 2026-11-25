#include "Money.h"

#include <stdexcept>

Money::Money(long long vnd) : vnd_(vnd) {
    if (vnd < 0) throw std::invalid_argument("Money không được âm: " + std::to_string(vnd));
}

Money Money::percentFloor(int percent) const {
    if (percent < 0 || percent > 100) throw std::invalid_argument("percent phải trong [0,100]");
    return Money(vnd_ * percent / 100);  // số nguyên không âm nên phép chia tự làm tròn xuống
}

Money& Money::operator+=(const Money& rhs) {
    vnd_ += rhs.vnd_;
    return *this;
}

Money& Money::operator-=(const Money& rhs) {
    if (rhs.vnd_ > vnd_) throw std::invalid_argument("Money: kết quả phép trừ âm");
    vnd_ -= rhs.vnd_;
    return *this;
}

Money operator*(const Money& a, int factor) {
    if (factor < 0) throw std::invalid_argument("Money: hệ số nhân âm");
    return Money(a.vnd_ * factor);
}

std::string Money::toString() const {
    const std::string digits = std::to_string(vnd_);
    std::string result;
    int count = 0;
    for (std::size_t i = digits.size(); i > 0; --i) {  // duyệt từ phải sang trái, cứ 3 chữ số chèn một dấu '.'
        if (count == 3) {
            result = "." + result;
            count = 0;
        }
        result = digits[i - 1] + result;
        ++count;
    }
    return result + " VND";
}

std::ostream& operator<<(std::ostream& os, const Money& money) { return os << money.toString(); }
