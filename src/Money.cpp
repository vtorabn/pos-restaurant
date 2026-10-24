#include "Money.h"

#include <ostream>
#include <stdexcept>

namespace pos
{
    Money::Money(std::int64_t vnd) : vnd_{vnd}
    {
        if (vnd < 0)
        {
            throw std::domain_error("Money: So tien khong duoc am!");
        }
    }

    Money Money::parse(std::string_view digits)
    {
        if (digits.empty() || digits.size() > 18)
            throw std::invalid_argument("Money::parse: Do dai khong hop le!");
        std::int64_t value = 0;
        for (const char c : digits)
        {
            if (c < '0' || c > '9')
                throw std::invalid_argument("Money::parse: Chi chap nhan chu so!");
            value = value * 10 + (c - '0');
        }
        return Money(value);
    }

    Money Money::percentFloor(int percent) const
    {
        if (percent < 0 || percent > 100)
            throw std::invalid_argument("percent phai nam trong [0;100]");
        return Money(vnd_ / 100 * percent + (vnd_ % 100) * percent / 100);
    }

    Money &Money::operator+=(Money rhs)
    {
        std::int64_t result = 0;
        if (__builtin_add_overflow(vnd_, rhs.vnd_, &result))
            throw std::overflow_error("Loi tran so khi cong!");
        vnd_ = result;
        return *this;
    }
    // Trong truong hop loi undeclared identifier
    /*  #include<limits>
        Money& Money::operator+=(Money rhs) {
        std::int64_t result = 0;
        if(rhs.vnd_ > std::numeric_limits<std::int64_t>::max() - vnd_)
            throw std::overflow_error("Loi tran so khi cong");
        vnd_ += rhs.vnd_;
        return *this;
        //hoac co the su dung INT64_MAX
        }*/
    Money &Money::operator-=(Money rhs)
    {
        if (rhs.vnd_ > vnd_)
            throw std::domain_error("Phep tru am!");
        vnd_ -= rhs.vnd_;
        return *this;
    }

    Money Money::multiply(std::int64_t factor) const
    {
        if (factor < 0)
            throw std::domain_error("He so nhan am!");
        std::int64_t result = 0;
        if (__builtin_mul_overflow(vnd_, factor, &result))
            throw std::overflow_error("Loi tran so khi nhan!");
        // Neu loi bien dich lam tuong tu ham +=
        return Money(result);
    }

    std::string Money::toString() const
    {
        std::string digits = std::to_string(vnd_);
        std::string grouped;
        int count = 0;
        for (auto it = digits.rbegin(); it != digits.rend(); ++it)
        {
            if (count == 3)
            {
                grouped.insert(grouped.begin(), '.');
                count = 0;
            }
            grouped.insert(grouped.begin(), *it);
            ++count;
        }
        return grouped + " VND";
    }

    std::ostream &operator<<(std::ostream &os, const Money &money)
    {
        return os << money.toString();
    }
} // namespace pos