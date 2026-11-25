#include "PosApp.h"

#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>

#include "CsvStorage.h"
#include "Exceptions.h"
#include "StringUtil.h"

PosApp::PosApp(const PosConfig& config, std::ostream& out) : config_(config), out_(out) {}

void PosApp::load() {
    // 1. Nạp dữ liệu từ file (Factory dựng món/khuyến mãi bên trong CsvStorage)
    menu_ = CsvStorage::loadMenu(dataPath("menu.csv"));
    tables_ = CsvStorage::loadTables(dataPath("tables.csv"));
    // Nếu đã có tồn kho lưu từ phiên trước thì dùng nó; nếu chưa có mới đọc dữ liệu mẫu.
    std::ifstream savedInventory(outPath("inventory_state.csv"));
    if (savedInventory) inventory_ = CsvStorage::loadInventory(outPath("inventory_state.csv"));
    else inventory_ = CsvStorage::loadInventory(dataPath("inventory.csv"));
    CsvStorage::loadPromotions(dataPath("promotions.csv"), promotionFactory_);

    // 2. Nhân viên: dữ liệu mẫu cố định trong mã (không có file staff.csv)
    auto waiter1 = std::make_unique<Waiter>("W01", "Lan");
    waiter1->assignTable("T01");
    waiter1->assignTable("T02");
    auto waiter2 = std::make_unique<Waiter>("W02", "Minh");
    waiter2->assignTable("T03");
    auto chefOwner = std::make_unique<Chef>("C01", "Hùng");
    Chef* chef = chefOwner.get();  // con trỏ không sở hữu, đối tượng do staff_ sở hữu
    chef_ = chef;
    staff_.clear();
    staff_.push_back(std::move(waiter1));
    staff_.push_back(std::move(waiter2));
    staff_.push_back(std::move(chefOwner));

    // 3. Dịch vụ
    kitchenLog_ = std::make_unique<KitchenLogObserver>(outPath("kitchen_log.txt"));
    orders_ = std::make_unique<OrderService>(menu_, tables_, billing_);

    const std::string billsPath = outPath("bills.csv");
    // Số hóa đơn kế tiếp nối theo số hóa đơn đã có trong file
    const std::vector<Bill> existingBills = CsvStorage::loadBills(billsPath);
    orders_->setNextBillNumber(static_cast<int>(existingBills.size()) + 1);
    int nextOrderNumber = 1;
    for (const Bill& bill : existingBills) {
        if (bill.orderId().size() > 1 && bill.orderId()[0] == 'O') {
            try {
                const int number = std::stoi(bill.orderId().substr(1));
                if (number >= nextOrderNumber) nextOrderNumber = number + 1;
            } catch (const std::exception&) {
                // Dữ liệu cũ không theo mẫu Oxxxx thì bỏ qua khi tính số tiếp theo.
            }
        }
    }

    kitchen_ = std::make_unique<KitchenService>(inventory_);
    kitchen_->attach(chef);                // Chef là một IOrderObserver
    kitchen_->attach(kitchenLog_.get());   // file log cũng là một IOrderObserver

    // Khôi phục order đang mở, bàn đã gộp và hàng đợi phiếu bếp.
    const SavedSession session = CsvStorage::loadSession(outPath("session_state.csv"));
    if (session.nextOrderNumber > nextOrderNumber) nextOrderNumber = session.nextOrderNumber;
    orders_->setNextOrderNumber(nextOrderNumber);
    int nextTicketNumber = session.nextTicketNumber;
    // Nếu mở dữ liệu cũ chưa có session_state.csv, đọc mã phiếu cuối từ log để tránh đánh số lại.
    std::ifstream oldKitchenLog(outPath("kitchen_log.txt"));
    std::string logLine;
    while (std::getline(oldKitchenLog, logLine)) {
        const std::string marker = "Phiếu bếp K";
        const std::size_t pos = logLine.find(marker);
        if (pos != std::string::npos) {
            const std::size_t start = pos + marker.size();
            std::size_t length = 0;
            while (start + length < logLine.size() && logLine[start + length] >= '0' &&
                   logLine[start + length] <= '9') ++length;
            if (length > 0) {
                try {
                    const int number = std::stoi(logLine.substr(start, length));
                    if (number >= nextTicketNumber) nextTicketNumber = number + 1;
                } catch (const std::exception&) {
                    // Bỏ qua dòng log cũ không có mã phiếu dạng Kxxxx.
                }
            }
        }
    }
    kitchen_->setNextTicketNumber(nextTicketNumber);
    for (const SavedOrder& saved : session.orders) {
        if (saved.tableIds.empty()) throw DataFileException(outPath("session_state.csv"), 0, "order đã lưu thiếu bàn");
        Order restored(saved.id, saved.tableIds.front());
        for (std::size_t i = 1; i < saved.tableIds.size(); ++i) restored.addRestoredTable(saved.tableIds[i]);
        for (const SavedOrderLine& line : saved.lines) {
            restored.addRestoredLine(menu_.get(line.itemId), line.quantity, Money(line.unitPrice), line.option, line.sent);
        }
        orders_->restoreOpenOrder(restored);
    }
    for (const SavedTicket& saved : session.tickets) {
        chef->onTicketSent(KitchenTicket(saved.id, saved.orderId, saved.tableIds, saved.lines));
    }

    // 4. Các nhóm lệnh console
    menuCommands_ = std::make_unique<MenuCommands>(menu_, [billsPath] { return CsvStorage::loadBills(billsPath); });
    orderCommands_ = std::make_unique<OrderCommands>(
        *orders_, tables_, promotionFactory_, [billsPath](const Bill& bill) { CsvStorage::appendBill(billsPath, bill); });
    kitchenCommands_ = std::make_unique<KitchenCommands>(*kitchen_, *orders_, *chef, inventory_);

    registry_ = CommandRegistry();
    menuCommands_->registerOn(registry_);
    orderCommands_->registerOn(registry_);
    kitchenCommands_->registerOn(registry_);
    registry_.add("staff", "staff", "Liệt kê nhân viên (gọi describe() đa hình)", 0,
                  [&](const std::vector<std::string>&, std::ostream& out) {
                      for (const auto& s : staff_) out << "  " << s->describe() << '\n';
                  });
    registry_.add("save", "save", "Lưu tồn kho và phiên làm việc hiện tại", 0,
                  [&](const std::vector<std::string>&, std::ostream& out) {
                      saveState();
                      out << "Đã lưu tồn kho và phiên làm việc.\n";
                  });
    registry_.add("restore", "restore", "Đọc lại tồn kho đã lưu từ output/inventory_state.csv", 0,
                  [&](const std::vector<std::string>&, std::ostream& out) {
                      restoreState();
                      out << "Đã khôi phục tồn kho từ " << outPath("inventory_state.csv") << '\n';
                  });
    registry_.add("help", "help", "Hiện danh sách lệnh", 0,
                  [&](const std::vector<std::string>&, std::ostream& out) { registry_.printHelp(out); });
    registry_.add("quit", "quit", "Lưu tồn kho và thoát", 0, [](const std::vector<std::string>&, std::ostream&) {});
    loaded_ = true;
}

void PosApp::saveState() {
    CsvStorage::saveInventory(outPath("inventory_state.csv"), inventory_);

    SavedSession session;
    if (orders_) {
        session.nextOrderNumber = orders_->nextOrderNumber();
        const std::vector<Order> openOrders = orders_->openOrders();
        for (const Order& order : openOrders) {
            SavedOrder saved;
            saved.id = order.id();
            saved.tableIds = order.tableIds();
            for (const OrderLine& line : order.lines()) {
                saved.lines.push_back({line.itemId(), line.quantity(), line.unitPrice().vnd(), line.sent(), line.option()});
            }
            session.orders.push_back(saved);
        }
    }
    if (kitchen_) session.nextTicketNumber = kitchen_->nextTicketNumber();
    if (chef_ != nullptr) {
        const std::vector<KitchenTicket> tickets = chef_->pendingTickets();
        for (const KitchenTicket& ticket : tickets) {
            session.tickets.push_back({ticket.id(), ticket.orderId(), ticket.tableIds(), ticket.lines()});
        }
    }
    CsvStorage::saveSession(outPath("session_state.csv"), session);
}

void PosApp::restoreState() {
    // loadInventory trả về kho MỚI; lỗi (file thiếu/hỏng) thì ném trước khi gán nên kho hiện tại không đổi.
    inventory_ = CsvStorage::loadInventory(outPath("inventory_state.csv"));
}


// Đọc lựa chọn dạng số; không để cin ở trạng thái lỗi khi người dùng nhập sai.
static bool readMenuChoice(std::istream& in, std::ostream& out, const std::string& prompt,
                           int minChoice, int maxChoice, int& choice, bool echoInput = false) {
    while (true) {
        if (!echoInput) out << prompt;

        std::string line;
        bool gotInput = false;
        while (std::getline(in, line)) {
            line = trim(line);
            if (echoInput && !line.empty() && line.front() == '#') {
                out << "\n" << trim(line.substr(1)) << '\n';
                continue;
            }
            gotInput = true;
            break;
        }
        if (!gotInput) return false;

        if (echoInput) out << prompt;
        std::istringstream parser(line);
        char extra = '\0';
        if ((parser >> choice) && !(parser >> extra) && choice >= minChoice && choice <= maxChoice) {
            if (echoInput) out << choice << '\n';
            return true;
        }
        out << "Lựa chọn không hợp lệ. Vui lòng nhập số từ " << minChoice << " đến " << maxChoice << ".\n";
    }
}

void PosApp::runMenu(std::istream& in, bool scripted) {
    if (!loaded_) throw std::logic_error("PosApp::runMenu gọi trước load()");

    bool active = true;
    auto ask = [&](const std::string& prompt, std::string& value) {
        if (!scripted) out_ << prompt;
        bool gotInput = false;
        while (std::getline(in, value)) {
            value = trim(value);
            if (scripted && !value.empty() && value.front() == '#') {
                out_ << "\n" << trim(value.substr(1)) << '\n';
                continue;
            }
            gotInput = true;
            break;
        }
        if (!gotInput) {
            active = false;
            return false;
        }
        value = trim(value);
        if (scripted) out_ << prompt << value << '\n';
        return true;
    };
    auto execute = [&](const std::string& command) {
        try {
            registry_.execute(command, out_);
            return true;
        } catch (const DataFileException&) {
            out_ << "\nKhông thể đọc hoặc lưu dữ liệu. Vui lòng kiểm tra thư mục output và các file dữ liệu.\n";
        } catch (const OutOfIngredientException& e) {
            out_ << "\nKhông đủ nguyên liệu " << e.ingredient() << ": cần " << e.required()
                 << ", hiện còn " << e.available() << ". Vui lòng điều chỉnh số lượng món.\n";
        } catch (const TableOccupiedException&) {
            out_ << "\nBàn đang được sử dụng. Vui lòng chọn bàn khác.\n";
        } catch (const NotFoundException&) {
            out_ << "\nKhông tìm thấy thông tin tương ứng. Vui lòng kiểm tra lại mã bàn, món hoặc phiếu.\n";
        } catch (const InvalidPromotionException&) {
            out_ << "\nMã khuyến mãi không hợp lệ hoặc chưa đáp ứng điều kiện áp dụng.\n";
        } catch (const InvalidDataException&) {
            out_ << "\nThông tin nhập chưa hợp lệ. Vui lòng kiểm tra và thử lại.\n";
        } catch (const PosException&) {
            out_ << "\nKhông thể thực hiện thao tác ở trạng thái hiện tại. Vui lòng kiểm tra thông tin và thử lại.\n";
        } catch (const std::exception&) {
            out_ << "\nĐã xảy ra lỗi hệ thống. Vui lòng thử lại.\n";
        }
        return false;
    };
    auto askToken = [&](const std::string& prompt, std::string& value, bool allowEmpty = false) {
        while (active) {
            if (!ask(prompt, value)) return false;
            if (allowEmpty && value.empty()) return true;
            std::istringstream parser(value);
            std::string first, extra;
            if ((parser >> first) && !(parser >> extra)) {
                value = first;
                return true;
            }
            out_ << "Vui lòng chỉ nhập một giá trị, không nhập nhiều mục cùng lúc.\n";
        }
        return false;
    };

    if (scripted) {
        out_ << "\n========== DEMO TỰ ĐỘNG QUA MENU SỐ ==========\n"
                "Các lựa chọn bên dưới được đọc từ data/demo_script.txt.\n";
    } else {
        out_ << "\nXin chào! Hãy chọn chức năng bằng số.\n";
    }

    bool mainMenuShown = false;
    while (active) {
        if (!mainMenuShown) {
            out_ << "\n========== QUẢN LÝ NHÀ HÀNG POS ==========\n"
                    "1. Quản lý bàn và gọi món\n"
                    "2. Quản lý thực đơn\n"
                    "3. Bếp và kho nguyên liệu\n"
                    "4. Thanh toán và khuyến mãi\n"
                    "5. Báo cáo doanh thu\n"
                    "6. Nhân viên và hệ thống\n"
                    "0. Thoát chương trình\n"
                    "==========================================\n";
            mainMenuShown = true;
        }
        int mainChoice = -1;
        if (!readMenuChoice(in, out_, "Lựa chọn của bạn: ", 0, 6, mainChoice, scripted)) break;

        if (mainChoice == 0) {
            active = false;
            break;
        }

        if (mainChoice == 1) {
            bool back = false;
            bool submenuShown = false;
            while (active && !back) {
                if (!submenuShown) {
                    out_ << "\n---------- QUẢN LÝ BÀN VÀ GỌI MÓN ----------\n"
                            "1. Xem danh sách bàn\n"
                            "2. Tìm bàn trống\n"
                            "3. Mở bàn\n"
                            "4. Thêm món vào order\n"
                            "5. Xóa món chưa gửi bếp\n"
                            "6. Xem order của bàn\n"
                            "7. Gộp hai bàn\n"
                            "8. Tách món sang bàn khác\n"
                            "0. Quay lại menu chính\n";
                    submenuShown = true;
                }
                int choice = -1;
                if (!readMenuChoice(in, out_, "Lựa chọn của bạn: ", 0, 8, choice, scripted)) break;
                if (choice == 0) { back = true; continue; }

                std::string table, item, quantity, target, items, seats;
                std::ostringstream command;
                switch (choice) {
                    case 1:
                        execute("tables");
                        break;
                    case 2:
                        if (askToken("Số chỗ tối thiểu (để trống = 1): ", seats, true))
                            execute(seats.empty() ? "free" : "free " + seats);
                        break;
                    case 3:
                        if (askToken("Nhập mã bàn cần mở: ", table)) execute("open " + table);
                        break;
                    case 4:
                        if (!askToken("Mã bàn: ", table) || !askToken("Mã món: ", item) ||
                            !askToken("Số lượng: ", quantity)) break;
                        try {
                            const MenuItem& selected = menu_.get(item);
                            std::string size;
                            if (selected.kind() == ItemKind::Drink) {
                                out_ << "Cỡ đồ uống: 1. S  2. M  3. L\n";
                                if (!askToken("Chọn cỡ: ", size)) break;
                                if (size == "1") size = "S";
                                else if (size == "2") size = "M";
                                else if (size == "3") size = "L";
                                else { out_ << "Cỡ đồ uống không hợp lệ.\n"; break; }
                            }
                            command << "add " << table << ' ' << item << ' ' << quantity;
                            if (!size.empty()) command << ' ' << size;
                            execute(command.str());
                        } catch (const NotFoundException& e) {
                            out_ << "Không tìm thấy món cần gọi. Vui lòng kiểm tra mã món.\n";
                        } catch (const std::exception&) {
                            out_ << "Không thể thêm món. Vui lòng kiểm tra thông tin.\n";
                        }
                        break;
                    case 5: {
                        if (!askToken("Mã bàn: ", table) || !askToken("Mã món cần giảm: ", item) ||
                            !askToken("Số lượng cần giảm: ", quantity)) break;
                        std::string size;
                        try {
                            const MenuItem& selected = menu_.get(item);
                            if (selected.kind() == ItemKind::Drink) {
                                out_ << "Cỡ cần giảm: 1. S  2. M  3. L\n";
                                if (!askToken("Chọn cỡ: ", size)) break;
                                if (size == "1") size = "S";
                                else if (size == "2") size = "M";
                                else if (size == "3") size = "L";
                                else { out_ << "Cỡ đồ uống không hợp lệ.\n"; break; }
                            }
                            execute("remove " + table + " " + item + " " + quantity +
                                    (size.empty() ? "" : " " + size));
                        } catch (const NotFoundException&) {
                            out_ << "Không tìm thấy món cần giảm. Vui lòng kiểm tra mã món.\n";
                        }
                        break;
                    }
                    case 6:
                        if (askToken("Mã bàn cần xem order: ", table)) execute("order " + table);
                        break;
                    case 7:
                        if (!askToken("Mã bàn nguồn: ", table) || !askToken("Mã bàn đích: ", target)) break;
                        execute("merge " + table + " " + target);
                        break;
                    case 8:
                        if (!askToken("Mã bàn nguồn: ", table) || !askToken("Mã bàn đích: ", target) ||
                            !ask("Nhập các mã món cần tách (cách nhau bằng dấu cách): ", items)) break;
                        execute("split " + table + " " + target + " " + items);
                        break;
                    default:
                        break;
                }
            }
            mainMenuShown = false;
        } else if (mainChoice == 2) {
            bool back = false;
            bool submenuShown = false;
            while (active && !back) {
                if (!submenuShown) {
                    out_ << "\n---------------- THỰC ĐƠN ----------------\n"
                            "1. Xem toàn bộ thực đơn\n"
                            "2. Tìm món theo tên\n"
                            "3. Lọc món theo loại\n"
                            "4. Lọc món theo khoảng giá\n"
                            "5. Sắp xếp thực đơn\n"
                            "0. Quay lại menu chính\n";
                    submenuShown = true;
                }
                int choice = -1;
                if (!readMenuChoice(in, out_, "Lựa chọn của bạn: ", 0, 5, choice, scripted)) break;
                if (choice == 0) { back = true; continue; }

                std::string keyword, kind, minPrice, maxPrice, sortKey, direction;
                switch (choice) {
                    case 1:
                        execute("menu");
                        break;
                    case 2:
                        if (ask("Nhập tên hoặc từ khóa món ăn: ", keyword)) execute("search " + keyword);
                        break;
                    case 3:
                        out_ << "Loại món: 1. Đồ ăn   2. Đồ uống   3. Combo\n";
                        if (!askToken("Chọn loại món: ", kind)) break;
                        if (kind == "1") execute("filter food");
                        else if (kind == "2") execute("filter drink");
                        else if (kind == "3") execute("filter combo");
                        else out_ << "Loại món không hợp lệ.\n";
                        break;
                    case 4:
                        if (!askToken("Giá thấp nhất (VND): ", minPrice) || !askToken("Giá cao nhất (VND): ", maxPrice)) break;
                        execute("price " + minPrice + " " + maxPrice);
                        break;
                    case 5:
                        out_ << "Sắp xếp theo: 1. Giá   2. Tên\n";
                        if (!askToken("Chọn tiêu chí: ", sortKey)) break;
                        if (sortKey == "1") sortKey = "price";
                        else if (sortKey == "2") sortKey = "name";
                        else { out_ << "Tiêu chí không hợp lệ.\n"; break; }
                        if (!askToken("Thứ tự: 1. Tăng dần   2. Giảm dần: ", direction)) break;
                        execute("sort " + sortKey + (direction == "2" ? " desc" : ""));
                        break;
                    default:
                        break;
                }
            }
            mainMenuShown = false;
        } else if (mainChoice == 3) {
            bool back = false;
            bool submenuShown = false;
            while (active && !back) {
                if (!submenuShown) {
                    out_ << "\n--------------- BẾP VÀ KHO ----------------\n"
                            "1. Gửi order xuống bếp\n"
                            "2. Xem phiếu bếp kế tiếp\n"
                            "3. Đầu bếp nhận chế biến phiếu kế tiếp\n"
                            "4. Xem tồn kho nguyên liệu\n"
                            "0. Quay lại menu chính\n";
                    submenuShown = true;
                }
                int choice = -1;
                if (!readMenuChoice(in, out_, "Lựa chọn của bạn: ", 0, 4, choice, scripted)) break;
                if (choice == 0) { back = true; continue; }
                std::string table;
                if (choice == 1) {
                    if (askToken("Mã bàn cần gửi bếp: ", table)) execute("send " + table);
                } else if (choice == 2) execute("tickets");
                else if (choice == 3) {
                    if (chef_ == nullptr || !chef_->hasTickets()) {
                        out_ << "Hiện không có phiếu bếp đang chờ chế biến.\n";
                    } else {
                        execute("cook");
                    }
                } else if (choice == 4) execute("stock");
            }
            mainMenuShown = false;
        } else if (mainChoice == 4) {
            bool back = false;
            bool submenuShown = false;
            while (active && !back) {
                if (!submenuShown) {
                    out_ << "\n---------- THANH TOÁN VÀ KHUYẾN MÃI ----------\n"
                            "1. Xem mã khuyến mãi\n"
                            "2. Thanh toán bàn\n"
                            "0. Quay lại menu chính\n";
                    submenuShown = true;
                }
                int choice = -1;
                if (!readMenuChoice(in, out_, "Lựa chọn của bạn: ", 0, 2, choice, scripted)) break;
                if (choice == 0) { back = true; continue; }
                if (choice == 1) execute("promos");
                else {
                    std::string table, promo;
                    if (!askToken("Mã bàn cần thanh toán: ", table) ||
                        !askToken("Mã khuyến mãi (để trống nếu không dùng): ", promo, true)) break;
                    const std::string suffix = promo.empty() ? "" : " " + promo;
                    if (execute("preview " + table + suffix)) {
                        std::string confirm;
                        while (active) {
                            if (!askToken("Xác nhận thanh toán? 1. Đồng ý  0. Hủy: ", confirm)) break;
                            if (confirm == "1") {
                                execute("pay " + table + suffix);
                                break;
                            }
                            if (confirm == "0") {
                                out_ << "Đã hủy thanh toán.\n";
                                break;
                            }
                            out_ << "Vui lòng nhập 1 để thanh toán hoặc 0 để hủy.\n";
                        }
                    }
                }
            }
            mainMenuShown = false;
        } else if (mainChoice == 5) {
            std::string count;
            if (askToken("Số món bán chạy muốn xem: ", count))
                execute("report " + count);
            mainMenuShown = false;
        } else if (mainChoice == 6) {
            bool back = false;
            bool submenuShown = false;
            while (active && !back) {
                if (!submenuShown) {
                    out_ << "\n--------- NHÂN VIÊN VÀ HỆ THỐNG ---------\n"
                            "1. Xem danh sách nhân viên\n"
                            "2. Lưu tồn kho hiện tại\n"
                            "3. Khôi phục tồn kho đã lưu\n"
                            "4. Hướng dẫn sử dụng\n"
                            "0. Quay lại menu chính\n";
                    submenuShown = true;
                }
                int choice = -1;
                if (!readMenuChoice(in, out_, "Lựa chọn của bạn: ", 0, 4, choice, scripted)) break;
                if (choice == 0) { back = true; continue; }

                if (choice == 1) {
                    execute("staff");
                } else if (choice == 2) {
                    execute("save");
                } else if (choice == 3) {
                    execute("restore");
                } else if (choice == 4) {
                    out_ << "\n---------------- HƯỚNG DẪN ----------------\n"
                            "- Chọn chức năng bằng cách nhập số tương ứng trong menu.\n"
                            "- Mỗi chức năng sẽ yêu cầu nhập thêm mã bàn, mã món hoặc số lượng nếu cần.\n"
                            "- Nhấn 0 trong menu con để quay lại menu chính.\n"
                            "- Chọn 0 tại menu chính để lưu dữ liệu và thoát.\n"
                            "- Dữ liệu đầu vào nằm trong thư mục data/, kết quả được ghi vào output/.\n";
                }
            }
            mainMenuShown = false;
        }
    }

    try {
        const std::size_t unfinished = orders_ ? orders_->openOrderCount() : 0;
        saveState();
        if (unfinished > 0) {
            out_ << "\nCòn " << unfinished << " order chưa thanh toán. Bàn, order, hàng đợi bếp và tồn kho đã được lưu để tiếp tục ở lần chạy sau.\n";
        }
        out_ << "Đã lưu dữ liệu. Tạm biệt.\n";
    } catch (const PosException&) {
        out_ << "Không thể lưu dữ liệu phiên làm việc. Vui lòng kiểm tra thư mục output và thử lại.\n";
    } catch (const std::exception&) {
        out_ << "Đã xảy ra lỗi khi lưu dữ liệu. Vui lòng kiểm tra thư mục output.\n";
    }
}

void PosApp::run(std::istream& in, bool echo) {
    if (!loaded_) throw std::logic_error("PosApp::run gọi trước load()");
    out_ << "=== POS Nhà hàng (gõ 'help' để xem lệnh, 'quit' để thoát) ===\n";
    std::string line;
    while (true) {
        if (!echo) out_ << "pos> ";
        if (!std::getline(in, line)) break;  // hết dữ liệu nhập
        const std::string text = trim(line);
        if (text.empty()) continue;
        if (echo) {
            if (text[0] == '#') {  // dòng chú thích trong kịch bản: in nguyên văn
                out_ << text << '\n';
                continue;
            }
            out_ << "pos> " << text << '\n';
        }
        if (toLower(text) == "quit" || toLower(text) == "exit") break;
        // try/catch ngoài cùng của vòng lặp: lỗi nghiệp vụ được báo rõ, dữ liệu đã được service giữ nguyên.
        try {
            registry_.execute(text, out_);
        } catch (const PosException&) {
            out_ << "Không thể thực hiện thao tác. Vui lòng kiểm tra thông tin và thử lại.\n";
        } catch (const std::exception&) {
            out_ << "Đã xảy ra lỗi hệ thống. Vui lòng thử lại.\n";
        }
    }
    try {
        const std::size_t unfinished = orders_ ? orders_->openOrderCount() : 0;
        saveState();
        if (unfinished > 0) {
            out_ << "Còn " << unfinished << " order chưa thanh toán; bàn, order, hàng đợi bếp và tồn kho đã được lưu.\n";
        }
        out_ << "Đã lưu dữ liệu. Tạm biệt.\n";
    } catch (const PosException&) {
        out_ << "Không thể lưu toàn bộ dữ liệu. Vui lòng kiểm tra thư mục output.\n";
    }
}
