#include <cstdio>
#include <iostream>
#include "Report.h"
#include "Restaurant.h"

static int failures = 0;

static void check(bool ok, const std::string& name) {
    if (ok) std::cout << "[PASS] " << name << "\n";
    else {
        std::cout << "[FAIL] " << name << "\n";
        ++failures;
    }
}

int main() {
    Restaurant r;
    r.tables().push_back(Table{"T01", 4});
    r.tables().push_back(Table{"T02", 4});
    r.tables().push_back(Table{"T03", 4});
    r.tables().push_back(Table{"T04", 4});
    r.tables().push_back(Table{"T05", 4});
    r.menu().load("test/fixtures/menu.csv");
    r.inventory().add("bánh phở", 100);
    r.inventory().add("thịt bò", 100);
    r.inventory().add("trà", 100);
    r.inventory().add("nguyên liệu combo", 100);

    check(Money{1000} + Money{500} == Money{1500}, "Money và toán tử cộng");
    check(r.menu().get("F01").unitPrice() == Money{50000}
        && r.menu().get("D01").unitPrice() == Money{30000}
        && r.menu().get("C01").unitPrice() == Money{76500}, "Kế thừa và đa hình MenuItem");
    check(r.menu().search("ph").size() == 1
        && r.menu().sortedByPrice().front()->getId() == "D01", "Tìm kiếm và sắp xếp STL");

    check(PromoFactory::create("GIAM10")->discount(Money{200000}) == Money{20000}
        && PromoFactory::create("VIP20")->discount(Money{400001}) == Money{80000}
        && PromoFactory::create("VIP20")->discount(Money{400000}) == Money{}, "Strategy và điều kiện VIP20");
    check(PromoFactory::create("GIAM50K")->discount(Money{300000}) == Money{50000}, "Khuyến mãi giảm tiền cố định");

    Inventory stock;
    stock.add("bánh phở", 3);
    stock.add("thịt bò", 1);
    bool noStock = false;
    try {
        stock.consume({{"bánh phở", 2}, {"thịt bò", 2}}, 1);
    } catch (const OutOfIngredient&) {
        noStock = true;
    }
    check(noStock && stock.get("bánh phở") == 3, "Exception safety khi thiếu nguyên liệu");

    Restaurant reservation;
    reservation.tables().push_back(Table{"T01", 4});
    reservation.tables().push_back(Table{"T02", 4});
    reservation.menu().load("test/fixtures/reservation_menu.csv");
    reservation.inventory().add("bánh phở", 3);
    reservation.openTable("T01", 2);
    reservation.openTable("T02", 2);
    reservation.addItem("T01", "F01", 1);
    bool reserved = false;
    try {
        reservation.addItem("T02", "F01", 1);
    } catch (const OutOfIngredient&) {
        reserved = true;
    }
    check(reserved && reservation.order("T02").getLines().empty(), "Kiểm tra nguyên liệu cộng dồn");

    r.openTable("T01", 2);
    bool occupied = false;
    try {
        r.openTable("T01", 2);
    } catch (const TableOccupied&) {
        occupied = true;
    }
    check(occupied, "Không mở lại bàn đang có khách");
    r.addItem("T01", "F01", 1);
    r.addItem("T01", "D01", 1);
    r.sendToKitchen("T01");
    check(r.kitchen().pending().size() == 2 && !r.log().entries().empty(), "Observer và ActivityLog");
    check(r.cookNext().itemId == "F01" && r.cookNext().itemId == "D01", "Bếp xử lý FIFO");
    Bill bill = r.checkout("T01", "NONE");
    check(bill.total > Money{} && !r.hasOrder("T01"), "Thanh toán và giải phóng bàn");

    r.openTable("T02", 2);
    r.openTable("T03", 1);
    r.addItem("T02", "D01", 1);
    r.sendToKitchen("T02");
    r.mergeTables("T02", "T03");
    check(r.table("T03").getGuests() == 3 && r.kitchen().pending().front().tableId == "T03", "Gộp bàn và chuyển phiếu bếp");
    r.cookNext();
    r.checkout("T03", "NONE");

    r.openTable("T04", 2);
    r.addItem("T04", "F01", 1);
    r.addItem("T04", "D01", 2);
    r.splitTable("T04", "T05", 1, {"D01"});
    check(r.order("T05").getLines().size() == 1 && r.order("T05").getLines()[0].qty == 2, "Tách bàn chuyển nguyên dòng món");
    r.sendToKitchen("T04");
    r.sendToKitchen("T05");
    r.cookNext();
    r.cookNext();
    check(r.order("T04").allCooked() && r.order("T05").allCooked(), "Chế biến Order sau khi tách bàn");
    r.checkout("T04", "NONE");
    r.checkout("T05", "NONE");

    const std::string path = "test/test_data.csv";
    r.inventory().save(path);
    Inventory loadedStock;
    loadedStock.load(path);
    check(loadedStock.get("bánh phở") == r.inventory().get("bánh phở"), "Đọc và lưu tồn kho CSV");
    r.billing().save(path);
    Billing loadedBills;
    loadedBills.load(path);
    check(loadedBills.all().size() == r.billing().all().size(), "Đọc và lưu lịch sử hóa đơn CSV");
    check(report::totalRevenue(r.billing().all()) > Money{}, "Báo cáo tổng doanh thu");
    std::remove(path.c_str());

    std::cout << (failures == 0 ? "\nTẤT CẢ KIỂM THỬ ĐẠT\n" : "\nCÓ KIỂM THỬ THẤT BẠI\n");
    return failures == 0 ? 0 : 1;
}
