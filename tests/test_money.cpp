// Unit test cho Money (value type tiền VND).
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>

#include "Money.h"

using pos::Money;

// Tạo, so sánh Money.
void test_construct_and_compare()
{
    assert(Money(0).vnd() == 0);
    assert(Money(55000) == Money(55000));
    assert(Money(1) < Money(2));
    assert(Money(2) >= Money(2));
    assert(Money{} == Money(0)); // mặc định = 0

    std::cout << "  [PASS] Test construct and compare\n";
}

// Bất biến: Money không bao giờ âm.
void test_negative_is_rejected()
{
    try
    {
        Money m(-1);
        (void)m;
        assert(false); // không được chạy tới đây
    }
    catch (const std::domain_error &)
    {
    }

    std::cout << "  [PASS] Test negative is rejected\n";
}

void test_add_sub_multiply()
{
    assert(Money(1000) + Money(500) == Money(1500));
    assert(Money(1000) - Money(1000) == Money(0));
    assert(Money(1000) * 3 == Money(3000));
    assert(3 * Money(1000) == Money(3000));

    Money m(100);
    m += Money(50);
    m -= Money(30);
    assert(m == Money(120));

    std::cout << "  [PASS] Test add, subtract, multiply\n";
}

// Trừ ra số âm: ném domain_error và giá trị cũ không đổi.
void test_subtraction_below_zero()
{
    Money m(100);
    try
    {
        m -= Money(101);
        assert(false);
    }
    catch (const std::domain_error &)
    {
    }
    assert(m == Money(100)); // giá trị không đổi khi lỗi

    try
    {
        Money r = Money(1) - Money(2);
        (void)r;
        assert(false);
    }
    catch (const std::domain_error &)
    {
    }

    std::cout << "  [PASS] Test subtraction below zero\n";
}

void test_negative_factor_and_overflow()
{
    try
    {
        Money r = Money(10) * -1;
        (void)r;
        assert(false);
    }
    catch (const std::domain_error &)
    {
    }

    const std::int64_t big = std::numeric_limits<std::int64_t>::max();
    try
    {
        Money r = Money(big) + Money(1);
        (void)r;
        assert(false);
    }
    catch (const std::overflow_error &)
    {
    }
    try
    {
        Money r = Money(big) * 2;
        (void)r;
        assert(false);
    }
    catch (const std::overflow_error &)
    {
    }

    std::cout << "  [PASS] Test negative factor and overflow\n";
}

// Phần trăm luôn làm tròn XUỐNG.
void test_percent_rounds_down()
{
    assert(Money(55000).percentFloor(10) == Money(5500));
    assert(Money(999).percentFloor(10) == Money(99)); // 99.9 -> 99
    assert(Money(1).percentFloor(50) == Money(0));    // 0.5 -> 0
    assert(Money(12345).percentFloor(0) == Money(0));
    assert(Money(12345).percentFloor(100) == Money(12345));

    std::cout << "  [PASS] Test percent rounds down\n";
}

void test_percent_boundaries_and_no_overflow()
{
    try
    {
        Money r = Money(100).percentFloor(-1);
        (void)r;
        assert(false);
    }
    catch (const std::invalid_argument &)
    {
    }
    try
    {
        Money r = Money(100).percentFloor(101);
        (void)r;
        assert(false);
    }
    catch (const std::invalid_argument &)
    {
    }

    const std::int64_t big = std::numeric_limits<std::int64_t>::max();
    assert(Money(big).percentFloor(100) == Money(big)); // phép tính không bị tràn số

    std::cout << "  [PASS] Test percent boundaries and no overflow\n";
}

void test_parse()
{
    assert(Money::parse("120000") == Money(120000));

    try
    {
        Money::parse("");
        assert(false);
    }
    catch (const std::invalid_argument &)
    {
    }
    try
    {
        Money::parse("12a");
        assert(false);
    }
    catch (const std::invalid_argument &)
    {
    }
    try
    {
        Money::parse("-5");
        assert(false);
    }
    catch (const std::invalid_argument &)
    {
    }
    try
    {
        Money::parse("9999999999999999999"); // vượt int64
        assert(false);
    }
    catch (const std::invalid_argument &)
    {
    }

    std::cout << "  [PASS] Test parse\n";
}

void test_formatting_and_stream_output()
{
    assert(Money(0).toString() == "0 VND");
    assert(Money(999).toString() == "999 VND");
    assert(Money(55000).toString() == "55.000 VND");
    assert(Money(1234567).toString() == "1.234.567 VND");

    std::ostringstream os;
    os << Money(5000);
    assert(os.str() == "5.000 VND");

    std::cout << "  [PASS] Test formatting and stream output\n";
}

int main()
{
    std::cout << "== test_money\n";
    test_construct_and_compare();
    test_negative_is_rejected();
    test_add_sub_multiply();
    test_subtraction_below_zero();
    test_negative_factor_and_overflow();
    test_percent_rounds_down();
    test_percent_boundaries_and_no_overflow();
    test_parse();
    test_formatting_and_stream_output();
    std::cout << "  => TAT CA TEST MONEY DAT\n";
    return 0;
}
