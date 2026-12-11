#include "Ui.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <map>
#include <set>
#include <vector>
#include "Report.h"
#include "Util.h"

namespace {
int readInt(const std::string& prompt, int lo, int hi) {
    while (true) {
        std::cout << prompt;
        int v{};
        if (std::cin >> v) {
            std::cin.ignore(10000, '\n');
            if (v >= lo && v <= hi) return v;
        } else {
            if (std::cin.eof()) return lo;  // hết dữ liệu nhập: về lựa chọn nhỏ nhất (0 = quay lại/thoát)
            std::cin.clear();
            std::cin.ignore(10000, '\n');
        }
        std::cout << "  (!) Vui lòng nhập số từ " << lo << " đến " << hi << "\n";
    }
}
std::string readLine(const std::string& prompt) {
    std::string s;
    std::cout << prompt;
    std::getline(std::cin, s);
    return s;
}
std::string readCode(const std::string& prompt) {  // đọc mã, tự viết hoa: f01 -> F01
    std::string s = readLine(prompt);
    for (char& ch : s) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    return s;
}
int choose(const std::string& title, const std::vector<std::string>& opts, const std::string& zero) {
    std::cout << "\n========== " << title << " ==========\n";
    for (std::size_t i = 0; i < opts.size(); ++i) std::cout << i + 1 << ". " << opts[i] << "\n";
    std::cout << "0. " << zero << "\n" << std::string(42, '=') << "\n";
    return readInt("Lựa chọn của bạn: ", 0, static_cast<int>(opts.size()));
}
void printItems(const std::vector<const MenuItem*>& items) {
    std::cout << pad("Mã", 5) << pad("Tên món", 28) << pad("Giá bán", 11) << "Chi tiết\n";
    for (const auto* it : items) std::cout << pad(it->getId(), 5) << pad(it->getName(), 28) << pad(it->unitPrice().str(), 11) << it->detail() << "\n";
    if (items.empty()) std::cout << "  (không có món phù hợp)\n";
}
void printLines(const std::vector<OrderLine>& lines, bool showStatus) {
    for (const auto& l : lines)
        std::cout << pad(l.name, 28) << pad("x" + std::to_string(l.qty), 6) << pad(l.total().str(), 11)
                  << (showStatus ? (!l.sent ? "[chưa gửi]" : l.cooked ? "[đã hoàn thành]" : "[đang chờ bếp]") : "") << "\n";
}
void printOrder(const Order& o) {
    std::cout << "--- Order " << o.getId() << " (Bàn " << o.getTableId() << ") ---\n";
    printLines(o.getLines(), true);
    std::cout << "Tạm tính: " << o.subtotal() << "\n";
}
void printBill(const Bill& b) {
    std::cout << "\n======== HÓA ĐƠN " << b.id << " - Bàn " << b.tableId << " ========\n";
    printLines(b.lines, false);
    std::cout << "Tạm tính: " << b.subtotal << "\nKhuyến mãi (" << b.promo << "): -" << b.discount << "\nTỔNG CỘNG: " << b.total << "\n";
}
}  // namespace

void Ui::loop(const std::string& title, const std::vector<std::string>& opts, const std::function<void(int)>& handle) {
    while (true) {
        int c = choose(title, opts, "Quay lại");
        if (c == 0) return;
        try {
            handle(c);
        } catch (const PosException& e) {  // mọi lỗi nghiệp vụ được bắt ở tầng giao diện
            std::cerr << "  [LỖI] " << e.what() << "\n";
        }
    }
}

std::string Ui::pickTable() {
    std::string code = readCode("Nhập mã bàn (ví dụ " + r.tables().front().getId() + "): ");
    r.table(code);  // ném NotFound nếu không có bàn này
    return code;
}

std::string Ui::pickPromo() {
    const auto& codes = PromoFactory::codes();
    std::cout << "Chọn khuyến mãi:\n";
    for (std::size_t i = 0; i < codes.size(); ++i)
        std::cout << "  " << i + 1 << ". " << codes[i] << " - " << PromoFactory::create(codes[i])->name() << "\n";
    return codes[static_cast<std::size_t>(readInt("Chọn: ", 1, static_cast<int>(codes.size()))) - 1];
}

// ---------- Nhóm 1: Bàn và gọi món ----------
void Ui::tableMenu() {
    loop("QUẢN LÝ BÀN VÀ GỌI MÓN", {"Xem sơ đồ bàn", "Mở bàn đón khách", "Gọi món", "Xem order của bàn", "Gửi order xuống bếp", "Gộp bàn", "Tách bàn (chuyển món chưa gửi bếp)", "Đóng bàn chưa gọi món"}, [this](int c) {
        switch (c) {
            case 1:
                std::cout << pad("Bàn", 6) << pad("Sức chứa", 10) << pad("Trạng thái", 16) << "Tạm tính\n";
                for (const auto& t : r.tables())
                    std::cout << pad(t.getId(), 6) << pad(std::to_string(t.getCapacity()) + " chỗ", 10)
                              << (t.occupied() ? pad("Có " + std::to_string(t.getGuests()) + " khách", 16) + r.order(t.getId()).subtotal().str() : "Trống") << "\n";
                break;
            case 2: {
                std::string t = pickTable();
                r.openTable(t, readInt("Số khách: ", 1, 50));
                std::cout << "  -> Đã mở bàn " << t << ".\n";
                break;
            }
            case 3: {
                std::string t = pickTable();
                r.order(t);  // báo lỗi sớm nếu bàn chưa mở
                while (true) {
                    try {
                        printItems(r.menu().list());
                        std::string id = readCode("Mã món (ví dụ F01, D01, C01): ");
                        r.addItem(t, id, readInt("Số lượng: ", 1, 100));
                        printOrder(r.order(t));
                    } catch (const PosException& e) {
                        std::cerr << "  [LỖI] " << e.what() << "\n";
                    }
                    if (readInt("Gọi thêm món? (1=Có, 0=Không): ", 0, 1) == 0) break;
                }
                break;
            }
            case 4: printOrder(r.order(pickTable())); break;
            case 5: r.sendToKitchen(pickTable()); std::cout << "  -> Đã gửi xuống bếp, bếp đã nhận phiếu (Observer).\n"; break;
            case 6: {
                std::string from = pickTable();
                std::cout << "Gộp vào bàn:\n";
                std::string to = pickTable();
                r.mergeTables(from, to);
                printOrder(r.order(to));
                break;
            }
            case 8: r.closeEmptyTable(pickTable()); std::cout << "  -> Đã đóng bàn.\n"; break;
            case 7: {
                std::string from = pickTable();
                std::string to = pickTable();
                int guests = readInt("Số khách chuyển sang bàn mới: ", 1, 50);
                std::set<std::string> items;
                while (true) {
                    std::string itemId = readCode("Mã món chưa gửi bếp cần chuyển (Enter để kết thúc): ");
                    if (itemId.empty()) break;
                    items.insert(itemId);
                }
                r.splitTable(from, to, guests, items);
                std::cout << "  -> Đã tách bàn. Order bàn " << from << ":\n";
                printOrder(r.order(from));
                std::cout << "Order bàn " << to << ":\n";
                printOrder(r.order(to));
                break;
            }
        }
    });
}

// ---------- Nhóm 2: Thực đơn ----------
void Ui::menuMenu() {
    loop("THỰC ĐƠN", {"Xem thực đơn", "Tìm món theo tên", "Sắp xếp món theo giá"}, [this](int c) {
        if (c == 1) printItems(r.menu().list());
        else if (c == 2) printItems(r.menu().search(readLine("Từ khóa: ")));
        else if (c == 3) printItems(r.menu().sortedByPrice());
    });
}

// ---------- Nhóm 3: Bếp và kho ----------
void Ui::kitchenMenu() {
    loop("BẾP VÀ KHO NGUYÊN LIỆU", {"Xem hàng đợi của bếp", "Nấu món tiếp theo", "Xem kho nguyên liệu", "Nhập thêm nguyên liệu"}, [this](int c) {
        switch (c) {
            case 1:
                for (const auto& t : r.kitchen().pending()) std::cout << "  Bàn " << t.tableId << " | Order " << t.orderId << " | " << t.name << " x" << t.qty << "\n";
                std::cout << "Đang chờ: " << r.kitchen().pending().size() << " phiếu\n";
                break;
            case 2: {
                Ticket t = r.cookNext();
                r.inventory().save(dir + "/inventory.csv");
                std::cout << "  -> Đã nấu xong: " << t.name << " x" << t.qty << " cho bàn " << t.tableId << ".\n";
                break;
            }
            case 3:
                for (const auto& [name, qty] : r.inventory().all()) std::cout << "  " << pad(name, 16) << qty << (qty <= 10 ? "  (!) sắp hết" : "") << "\n";
                break;
            case 4: {
                std::string name = readLine("Tên nguyên liệu: ");
                if (r.inventory().all().count(name) == 0) throw NotFound("Kho chưa có nguyên liệu '" + name + "' (kiểm tra lại tên)");
                r.inventory().add(name, readInt("Số lượng nhập: ", 1, 100000));
                r.inventory().save(dir + "/inventory.csv");
                std::cout << "  -> Tồn kho " << name << ": " << r.inventory().get(name) << "\n";
                break;
            }
        }
    });
}

// ---------- Nhóm 4: Thanh toán và khuyến mãi ----------
void Ui::paymentMenu() {
    loop("THANH TOÁN VÀ KHUYẾN MÃI", {"Xem hóa đơn tạm tính", "Thanh toán cho bàn"}, [this](int c) {
        std::string t = pickTable();
        std::string promo = pickPromo();
        if (c == 1) printBill(r.billing().build(r.order(t), promo));
        else {
            printOrder(r.order(t));
            Bill bill = r.checkout(t, promo);
            printBill(bill);
            r.billing().save(dir + "/bills.csv");
            std::cout << "  -> Thanh toán tiền mặt thành công, bàn đã được giải phóng.\n";
        }
    });
}

// ---------- Nhóm 5: Báo cáo ----------
void Ui::reportMenu() {
    loop("BÁO CÁO DOANH THU", {"Tổng doanh thu", "Top món bán chạy"}, [this](int c) {
        const auto& bills = r.billing().all();
        switch (c) {
            case 1: std::cout << "  Số hóa đơn: " << bills.size() << " | Tổng doanh thu: " << report::totalRevenue(bills) << "\n"; break;
            case 2:
                for (const auto& [name, qty] : report::topItems(bills, 5)) std::cout << "  " << pad(name, 28) << qty << " phần\n";
                break;
        }
    });
}

// ---------- Nhóm 6: Hệ thống ----------
void Ui::systemMenu() {
    loop("HỆ THỐNG", {"Xem lịch sử tương tác", "Chạy demo tự động (OOP + ngoại lệ)"}, [this](int c) {
        if (c == 1) {
            for (const auto& e : r.log().entries()) std::cout << "  - " << e << "\n";
            if (r.log().entries().empty()) std::cout << "  (chưa có hoạt động)\n";
        } else demo();
    });
}

// Kịch bản mẫu: một buổi phục vụ từ đầu đến cuối. Chạy trên một Restaurant riêng nên không đổi dữ liệu thật.
void Ui::demo() {
    Restaurant d;
    d.loadAll(dir);  // demo dùng dữ liệu nền trên một nhà hàng riêng
    const std::size_t firstDemoBill = d.billing().all().size();
    for (const char* n : {"bánh phở", "thịt bò", "trà", "đào", "bún", "thịt heo", "cà phê", "sữa"}) d.inventory().add(n, 10);  // đủ nguyên liệu cho kịch bản
    auto title = [](const std::string& s) { std::cout << "\n>>> " << s << "\n"; };
    auto note = [](const std::string& tag, const std::string& s) { std::cout << "    [" << tag << "] " << s << "\n"; };
    auto cookAll = [&d]() {
        while (!d.kitchen().pending().empty()) {
            Ticket t = d.cookNext();
            std::cout << "    bếp nấu xong: " << t.name << " x" << t.qty << " (bàn " << t.tableId << ")\n";
        }
    };
    std::cout << "======== KỊCH BẢN DEMO: MỘT BUỔI PHỤC VỤ ========\n";
    title("Bước 1: Khách vào bàn T01 (2 người)");
    d.openTable("T01", 2);
    try { d.openTable("T01", 2); } catch (const TableOccupied& e) { note("Ngoại lệ", std::string("nhân viên mở nhầm lần nữa -> ") + e.what()); }
    title("Bước 2: Gọi 2 Phở bò, 1 Trà đào, 1 Combo Phở và Trà đào");
    d.addItem("T01", "F01", 2);
    d.addItem("T01", "D01", 1);
    d.addItem("T01", "C01", 1);
    printOrder(d.order("T01"));
    note("Đa hình", "Drink tính phụ thu theo cỡ; Combo có giá bán riêng theo gói là " + d.menu().get("C01").unitPrice().str() + ", không cộng giá lẻ");
    title("Bước 3: Gửi order xuống bếp");
    d.sendToKitchen("T01");
    note("Observer", "Restaurant báo cho bếp và nhật ký cùng lúc; bếp nhận " + std::to_string(d.kitchen().pending().size()) + " phiếu");
    title("Bước 4: Bếp nấu theo FIFO");
    int before = d.inventory().get("bánh phở");
    cookAll();
    note("Kho", "bánh phở " + std::to_string(before) + " -> " + std::to_string(d.inventory().get("bánh phở")) + " (trừ theo công thức món)");
    title("Bước 5: Bàn T02 (3 người) gọi Bún chả + Cà phê sữa rồi ghép vào T01");
    d.openTable("T02", 3);
    d.addItem("T02", "F02", 2);
    d.addItem("T02", "D02", 1);
    d.mergeTables("T02", "T01");
    d.sendToKitchen("T01");
    cookAll();
    printOrder(d.order("T01"));
    title("Bước 6: Tách bàn T04 sang T05, chuyển toàn bộ dòng Cà phê sữa chưa gửi bếp");
    d.openTable("T04", 2);
    d.addItem("T04", "F02", 1);
    d.addItem("T04", "D02", 2);
    d.splitTable("T04", "T05", 1, {"D02"});
    printOrder(d.order("T04"));
    printOrder(d.order("T05"));
    d.sendToKitchen("T04");
    d.sendToKitchen("T05");
    cookAll();
    printBill(d.checkout("T04", "NONE"));
    printBill(d.checkout("T05", "NONE"));
    title("Bước 7: Bàn T03 gọi quá nhiều phở, kiểm tra nguyên liệu ngay lúc gọi");
    int many = std::max(100, d.inventory().get("bánh phở") + 1);
    d.openTable("T03", 4);
    int stock = d.inventory().get("bánh phở");
    try { d.addItem("T03", "F01", many); }
    catch (const OutOfIngredient& e) { note("Ngoại lệ", e.what()); }
    note("An toàn nghiệp vụ", "order chưa được chấp nhận, không có phiếu gửi bếp và kho vẫn " + std::to_string(d.inventory().get("bánh phở")) + " (trước đó " + std::to_string(stock) + ")");
    d.inventory().add("bánh phở", many);
    d.inventory().add("thịt bò", many);
    d.addItem("T03", "F01", many);
    d.sendToKitchen("T03");
    cookAll();
    title("Bước 8: Thanh toán bàn T01 với mã GIAM10 bằng tiền mặt");
    printBill(d.checkout("T01", "GIAM10"));
    note("Strategy", "GIAM10, VIP20 và GIAM50K dùng các chính sách khuyến mãi có thể thay đổi độc lập");
    title("Bước 9: Bàn T03 áp dụng VIP20 và thanh toán tiền mặt");
    printBill(d.checkout("T03", "VIP20"));
    title("Bước 10: Báo cáo doanh thu của kịch bản demo");
    const auto& allBills = d.billing().all();
    std::vector<Bill> demoBills;
    for (std::size_t i = firstDemoBill; i < allBills.size(); ++i) demoBills.push_back(allBills[i]);
    std::cout << "    Số hóa đơn: " << demoBills.size() << " | Tổng doanh thu: " << report::totalRevenue(demoBills) << "\n";
    for (const auto& [name, qty] : report::topItems(demoBills, 3)) std::cout << "    Top: " << pad(name, 26) << qty << " phần\n";
    title("Bước 11: Nhật ký tương tác");
    for (const auto& e : d.log().entries()) std::cout << "    - " << e << "\n";
    note("Observer", "bếp và ActivityLog cùng nhận thông báo từ Restaurant");
}

void Ui::run() {
    std::cout << "Xin chào! Hãy chọn chức năng bằng số.\n";
    while (true) {
        int c = choose("QUẢN LÝ NHÀ HÀNG POS", {"Quản lý bàn và gọi món", "Quản lý thực đơn", "Bếp và kho nguyên liệu", "Thanh toán và khuyến mãi", "Báo cáo doanh thu", "Lịch sử tương tác và hệ thống"}, "Thoát chương trình");
        switch (c) {
            case 1: tableMenu(); break;
            case 2: menuMenu(); break;
            case 3: kitchenMenu(); break;
            case 4: paymentMenu(); break;
            case 5: reportMenu(); break;
            case 6: systemMenu(); break;
            default:
                std::cout << "Tạm biệt!\n";
                return;
        }
    }
}
