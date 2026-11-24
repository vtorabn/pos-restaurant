// Unit test cho các chiến lược khuyến mãi (Strategy) và PromotionFactory.
#include <cassert>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "Exceptions.h"
#include "IPromotion.h"
#include "PromotionFactory.h"
#include "test_utils.hpp"

using namespace pos;
using pos_test::MutableItem;

namespace {
// Tạo order một dòng cho nhanh.
Order orderWith(const MenuItem& item, int qty) {
    Order o("O1", "T01");
    o.addLine(item, qty);
    return o;
}
}  // namespace

void test_percent_promotion_rounds_down() {
    MutableItem odd("M", "odd", 1005);
    const Order o = orderWith(odd, 1);
    assert(PercentPromotion("P", 10).discount(o) == Money(100));  // 100,5 -> 100
    assert(PercentPromotion("P", 100).discount(o) == Money(1005));

    std::cout << "  [PASS] Test percent promotion rounds down\n";
}

void test_percent_promotion_validates_range() {
    try {
        PercentPromotion("P", 0);
        assert(false);
    } catch (const InvalidPromotionException&) {
    }
    try {
        PercentPromotion("P", 101);
        assert(false);
    } catch (const InvalidPromotionException&) {
    }
    try {
        PercentPromotion("", 10);
        assert(false);
    } catch (const InvalidPromotionException&) {
    }

    PercentPromotion low("P", 1);     // biên dưới hợp lệ
    PercentPromotion high("P", 100);  // biên trên hợp lệ
    assert(low.code() == "P");
    assert(high.code() == "P");

    std::cout << "  [PASS] Test percent promotion validates range\n";
}

void test_fixed_promotion_min_spend_boundary() {
    MutableItem m("M", "m", 100000);
    const FixedAmountPromotion promo("F", Money(50000), Money(200000));
    assert(promo.discount(orderWith(m, 1)) == Money(0));      // 100.000 < 200.000: không giảm
    assert(promo.discount(orderWith(m, 2)) == Money(50000));  // đúng biên 200.000: được giảm

    MutableItem m2("M2", "m2", 199999);
    assert(promo.discount(orderWith(m2, 1)) == Money(0));  // thiếu 1 đồng: không giảm

    std::cout << "  [PASS] Test fixed promotion min spend boundary\n";
}

void test_fixed_promotion_never_exceeds_subtotal() {
    MutableItem m("M", "m", 30000);
    const FixedAmountPromotion promo("F", Money(50000), Money(0));
    assert(promo.discount(orderWith(m, 1)) == Money(30000));  // bị cắt về đúng tạm tính

    try {
        FixedAmountPromotion("F", Money(0), Money(0));  // số tiền giảm 0 là sai
        assert(false);
    } catch (const InvalidPromotionException&) {
    }

    std::cout << "  [PASS] Test fixed promotion never exceeds subtotal\n";
}

// Mua N tặng 1, tính theo từng dòng.
void test_buy_n_get_one() {
    const Menu menu = pos_test::buildSampleMenu();
    const BuyNGetOnePromotion promo("B", "F02", 3);  // mua 3 tặng 1

    assert(promo.discount(orderWith(menu.get("F02"), 3)) == Money(0));      // chưa đủ
    assert(promo.discount(orderWith(menu.get("F02"), 4)) == Money(50000));  // tặng 1
    assert(promo.discount(orderWith(menu.get("F02"), 7)) == Money(50000));
    assert(promo.discount(orderWith(menu.get("F02"), 8)) == Money(100000));  // tặng 2
    assert(promo.discount(orderWith(menu.get("F01"), 8)) == Money(0));  // món khác: không áp dụng

    try {
        BuyNGetOnePromotion("B", "F02", 0);
        assert(false);
    } catch (const InvalidPromotionException&) {
    }
    try {
        BuyNGetOnePromotion("B", "F02", 11);
        assert(false);
    } catch (const InvalidPromotionException&) {
    }
    try {
        BuyNGetOnePromotion("B", "", 3);
        assert(false);
    } catch (const InvalidPromotionException&) {
    }

    std::cout << "  [PASS] Test buy N get one\n";
}

// LSP: mọi chiến lược gọi qua con trỏ IPromotion đều tôn trọng 0 <= giảm <= tạm tính.
void test_strategy_contract_via_base_pointer() {
    const Menu menu = pos_test::buildSampleMenu();
    std::vector<std::unique_ptr<IPromotion>> promos;
    promos.push_back(std::make_unique<PercentPromotion>("A", 100));
    promos.push_back(std::make_unique<FixedAmountPromotion>("B", Money(1000000), Money(0)));
    promos.push_back(std::make_unique<BuyNGetOnePromotion>("C", "F01", 1));

    Order o("O1", "T01");
    o.addLine(menu.get("F01"), 99);
    o.addLine(menu.get("D01"), 1);

    for (const auto& p : promos) {
        assert(p->discount(o) <= o.subtotal());
        assert(!p->describe().empty());
    }

    std::cout << "  [PASS] Test strategy contract via base pointer\n";
}

// ---------- PromotionFactory ----------
void test_promotion_factory_creates_registered_codes() {
    PromotionFactory factory;
    factory.addDefinition({"PERCENT", "GIAM10", 10, 0, ""});
    factory.addDefinition({"FIXED", "GIAM50K", 50000, 200000, ""});
    factory.addDefinition({"BUYNGET1", "MUA3", 3, 0, "F02"});
    assert(factory.codes().size() == 3);

    const auto giam10 = factory.create("GIAM10");  // giữ đối tượng sống vì code() trả về tham chiếu
    assert(giam10->code() == "GIAM10");

    const Menu menu = pos_test::buildSampleMenu();
    assert(factory.create("MUA3")->discount(orderWith(menu.get("F02"), 4)) == Money(50000));

    std::cout << "  [PASS] Test promotion factory creates registered codes\n";
}

void test_promotion_factory_errors() {
    PromotionFactory factory;
    factory.addDefinition({"PERCENT", "GIAM10", 10, 0, ""});

    try {
        factory.create("KHONGCO");
        assert(false);
    } catch (const InvalidPromotionException&) {
    }  // mã lạ
    try {
        factory.addDefinition({"PERCENT", "GIAM10", 20, 0, ""});
        assert(false);
    } catch (const InvalidPromotionException&) {
    }  // trùng mã
    try {
        factory.addDefinition({"PERCENT", "BAD", 150, 0, ""});
        assert(false);
    } catch (const InvalidPromotionException&) {
    }  // tham số sai
    try {
        factory.addDefinition({"PERCENT", "NEG", -5, 0, ""});
        assert(false);
    } catch (const InvalidPromotionException&) {
    }  // tham số âm
    try {
        factory.addDefinition({"UNKNOWN", "X", 1, 0, ""});
        assert(false);
    } catch (const InvalidPromotionException&) {
    }  // loại lạ
    try {
        factory.addDefinition({"PERCENT", "", 10, 0, ""});
        assert(false);
    } catch (const InvalidPromotionException&) {
    }  // mã rỗng

    assert(factory.codes().size() == 1);  // định nghĩa lỗi không được lưu
    assert(factory.create("GIAM10")->describe().find("10%") != std::string::npos);

    std::cout << "  [PASS] Test promotion factory errors\n";
}

// OCP: thêm chiến lược mới chỉ bằng cách đăng ký creator.
void test_promotion_factory_extensible() {
    struct HalfPromotion final : IPromotion {
        explicit HalfPromotion(std::string c) : code_(std::move(c)) {
        }
        const std::string& code() const noexcept override {
            return code_;
        }
        std::string describe() const override {
            return "giam mot nua";
        }
        Money discount(const Order& o) const override {
            return o.subtotal().percentFloor(50);
        }
        std::string code_;
    };

    PromotionFactory factory;
    factory.registerType(
        "HALF", [](const PromotionSpec& s) { return std::make_unique<HalfPromotion>(s.code); });
    factory.addDefinition({"HALF", "NUA", 0, 0, ""});

    const Menu menu = pos_test::buildSampleMenu();
    assert(factory.create("NUA")->discount(orderWith(menu.get("F01"), 2)) == Money(55000));

    try {
        factory.registerType("half",
                             [](const PromotionSpec&) { return std::unique_ptr<IPromotion>{}; });
        assert(false);
    } catch (const std::logic_error&) {  // đăng ký trùng loại là lỗi lập trình
    }

    std::cout << "  [PASS] Test promotion factory extensible\n";
}

int main() {
    std::cout << "== test_promotion\n";
    test_percent_promotion_rounds_down();
    test_percent_promotion_validates_range();
    test_fixed_promotion_min_spend_boundary();
    test_fixed_promotion_never_exceeds_subtotal();
    test_buy_n_get_one();
    test_strategy_contract_via_base_pointer();
    test_promotion_factory_creates_registered_codes();
    test_promotion_factory_errors();
    test_promotion_factory_extensible();
    std::cout << "  => TAT CA TEST PROMOTION DAT\n";
    return 0;
}
