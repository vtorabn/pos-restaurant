#include "Billing.h"
#include "Exceptions.h"
#include "Util.h"

PercentDiscount::PercentDiscount(int p, Money minBill) : percent{p}, minBill{minBill} {
    if (p <= 0 || p > 100) throw InvalidInput("Phần trăm giảm giá phải từ 1 đến 100");
}

std::string PercentDiscount::name() const {
    return minBill.value() > 0 ? "Giảm " + std::to_string(percent) + "% cho hóa đơn trên " + minBill.str()
                              : "Giảm " + std::to_string(percent) + "% tổng hóa đơn";
}

std::unique_ptr<DiscountPolicy> PromoFactory::create(const std::string& code) {
    if (code == "NONE") return std::make_unique<NoDiscount>();
    if (code == "GIAM10") return std::make_unique<PercentDiscount>(10);
    if (code == "VIP20") return std::make_unique<PercentDiscount>(20, Money{400000});
    if (code == "GIAM50K") return std::make_unique<FixedDiscount>(Money{50000}, Money{300000});
    throw InvalidInput("Mã khuyến mãi không hợp lệ: " + code);
}

Bill Billing::build(const Order& order, const std::string& promoCode) const {
    if (order.getLines().empty()) throw InvalidInput("Bàn chưa gọi món nào");
    auto promo = PromoFactory::create(promoCode);
    Bill b;
    b.tableId = order.getTableId();
    b.lines = order.getLines();
    b.promo = promoCode;
    b.subtotal = order.subtotal();
    b.discount = promo->discount(b.subtotal);
    b.total = b.subtotal - b.discount;
    return b;
}

Bill Billing::checkout(const Order& order, const std::string& promoCode) {
    Bill b = build(order, promoCode);
    b.id = makeCode("B", static_cast<int>(bills_.size()) + 1);
    bills_.push_back(b);
    return b;
}

void Billing::save(const std::string& path) const {
    std::ofstream out = openOut(path);
    for (const auto& b : bills_) {
        out << b.id << ';' << b.tableId << ';' << b.promo << ';' << b.subtotal.value() << ';'
            << b.discount.value() << ';' << b.total.value() << ';';
        for (std::size_t i = 0; i < b.lines.size(); ++i) {
            const auto& l = b.lines[i];
            out << (i ? "|" : "") << l.itemId << ':' << l.name << ':' << l.qty << ':' << l.unitPrice.value();
        }
        out << '\n';
    }
    out.close();
    if (!out) throw FileError("Lỗi khi ghi file: " + path);
}

void Billing::load(const std::string& path) {
    std::vector<Bill> loaded;
    for (const auto& f : readCsv(path, 7)) {
        if (f[0] != makeCode("B", static_cast<int>(loaded.size()) + 1)) throw FileError("Mã hóa đơn phải liên tục B01, B02...: " + f[0]);
        Bill b;
        b.id = f[0];
        checkPrefix(f[1], 'T');
        PromoFactory::create(f[2]);  // mã khuyến mãi phải có thật
        b.tableId = f[1];
        b.promo = f[2];
        b.subtotal = Money{parseNumber<long long>(f[3])}, b.discount = Money{parseNumber<long long>(f[4])};
        b.total = Money{parseNumber<long long>(f[5])};
        for (const auto& s : split(f[6], '|')) {
            Row p = split(s, ':');
            if (p.size() != 4) throw FileError("Dòng món trong hóa đơn sai định dạng: " + s);
            if (p[0].size() != 3 || std::string{"FDC"}.find(p[0][0]) == std::string::npos) throw FileError("Mã món lạ: " + p[0]);
            int qty = parseNumber<int>(p[2]);
            long long price = parseNumber<long long>(p[3]);
            if (qty <= 0 || qty > 1000000 || price <= 0 || price > 1000000000) throw FileError("Số lượng hoặc đơn giá món không hợp lệ: " + s);
            b.lines.push_back(OrderLine{p[0], p[1], Money{price}, qty, true});
        }
        Money sum;
        for (const auto& l : b.lines) sum = sum + l.total();
        if (!(sum == b.subtotal)) throw FileError("Hóa đơn " + b.id + " có số tiền không khớp");
        if (b.discount.value() < 0 || b.discount > b.subtotal || !(b.total == b.subtotal - b.discount))
            throw FileError("Hóa đơn " + b.id + " có giảm giá hoặc tổng tiền không hợp lệ");
        loaded.push_back(b);
    }
    bills_.swap(loaded);
}
