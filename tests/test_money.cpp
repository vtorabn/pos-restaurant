#include "test_utils.hpp"

int main() {
    check(Money(5000) + Money(2500) == Money(7500), "cong tien");
    check(Money(5000) - Money(2000) == Money(3000), "tru tien");
    check(Money(1000) * 3 == Money(3000) && 3 * Money(1000) == Money(3000), "nhan voi so nguyen");
    check(Money(999).percentFloor(10) == Money(99), "phan tram lam tron xuong");
    check(Money(5000) < Money(6000) && Money(6000) >= Money(6000), "so sanh Money");
    check(Money(55000).toString() == "55.000 VND", "dinh dang 55.000 VND");
    check(Money(0).toString() == "0 VND", "dinh dang 0 VND");
    check(Money(1234567).toString() == "1.234.567 VND", "dinh dang hang trieu");

    bool caught = false;
    try {
        Money invalid(-1);
    } catch (const std::invalid_argument&) {
        caught = true;
    } catch (const std::exception&) {
    }
    check(caught, "khong chap nhan so tien am");

    caught = false;
    try {
        (void)(Money(100) - Money(200));
    } catch (const std::invalid_argument&) {
        caught = true;
    } catch (const std::exception&) {
    }
    check(caught, "phep tru khong tao so tien am");

    Money amount(100);
    try {
        amount -= Money(200);
    } catch (const std::invalid_argument&) {
    }
    check(amount == Money(100), "phep tru loi khong lam thay doi gia tri ban dau");
    return finishTest("test_money");
}
