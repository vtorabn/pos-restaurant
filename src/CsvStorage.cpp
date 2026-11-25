#include "CsvStorage.h"

#include <fstream>
#include <functional>
#include <sstream>

#include "Exceptions.h"
#include "MenuItemFactory.h"
#include "StringUtil.h"

static const std::vector<std::string> kMenuHeader{"type", "id", "name", "price", "attr1", "attr2", "ingredients"};
static const std::vector<std::string> kTablesHeader{"id", "seats"};
static const std::vector<std::string> kInventoryHeader{"name", "quantity"};
static const std::vector<std::string> kPromotionsHeader{"type", "code", "param1", "param2", "itemId"};
static const std::vector<std::string> kBillsHeader{"billId", "orderId", "tables", "promo",
                                                   "discount", "itemId", "itemName", "quantity", "unitPrice"};
static const std::vector<std::string> kSessionHeader{"type", "id", "reference", "tables", "itemId",
                                                     "quantity", "unitPrice", "sent", "option", "itemName", "number"};

static std::string joinCells(const std::vector<std::string>& cells) {
    std::string text;
    for (std::size_t i = 0; i < cells.size(); ++i) text += (i ? "," : "") + cells[i];
    return text;
}

// Chạy `action` cho từng dòng. Lỗi nghiệp vụ/dữ liệu của dòng nào thì được gói lại kèm đường dẫn + số dòng đó.
static void forEachRow(const std::string& path, const std::vector<CsvRow>& rows,
                       const std::function<void(const CsvRow&)>& action) {
    for (const CsvRow& row : rows) {
        try {
            action(row);
        } catch (const DataFileException&) {
            throw;  // đã có đủ thông tin, ném tiếp
        } catch (const std::exception& e) {
            throw DataFileException(path, row.line, e.what());
        }
    }
}

static void checkNoComma(const std::string& value, const std::string& field) {
    if (value.find(',') != std::string::npos) {
        throw InvalidDataException("trường " + field + " không được chứa dấu phẩy");
    }
}

std::vector<CsvRow> CsvStorage::readRows(const std::string& path, const std::vector<std::string>& expectedHeader) {
    std::ifstream in(path);  // RAII: tự đóng file khi ra khỏi hàm (kể cả khi ném lỗi)
    if (!in) throw DataFileException(path, 0, "không mở được file để đọc");

    std::vector<CsvRow> rows;
    std::string raw;
    int lineNo = 0;
    bool headerSeen = false;
    while (std::getline(in, raw)) {
        ++lineNo;
        const std::string text = trim(raw);
        if (text.empty() || text[0] == '#') continue;  // bỏ dòng trống và dòng chú thích

        std::vector<std::string> cells = split(text, ',');
        for (std::string& c : cells) c = trim(c);

        if (!headerSeen) {
            if (cells != expectedHeader) {
                throw DataFileException(path, lineNo, "tiêu đề sai; cần: " + joinCells(expectedHeader));
            }
            headerSeen = true;
            continue;
        }
        if (cells.size() != expectedHeader.size()) {
            throw DataFileException(path, lineNo, "cần " + std::to_string(expectedHeader.size()) + " cột, có " +
                                                      std::to_string(cells.size()));
        }
        rows.push_back({lineNo, cells});
    }
    if (!headerSeen) throw DataFileException(path, 0, "file rỗng, thiếu dòng tiêu đề");
    return rows;
}

Menu CsvStorage::loadMenu(const std::string& path) {
    const std::vector<CsvRow> rows = readRows(path, kMenuHeader);
    Menu menu;
    forEachRow(path, rows, [&](const CsvRow& r) {
        const std::vector<std::string>& c = r.cells;
        MenuItemRecord record{c[0], c[1], c[2], c[3], c[4], c[5], c[6]};
        menu.add(MenuItemFactory::create(record, menu));  // Factory dựng đúng lớp con (Food/Drink/Combo)
    });
    return menu;
}

TableManager CsvStorage::loadTables(const std::string& path) {
    const std::vector<CsvRow> rows = readRows(path, kTablesHeader);
    TableManager tables;
    forEachRow(path, rows, [&](const CsvRow& r) {
        tables.add(Table(r.cells[0], parseInt(r.cells[1], "seats")));
    });
    return tables;
}

Inventory CsvStorage::loadInventory(const std::string& path) {
    const std::vector<CsvRow> rows = readRows(path, kInventoryHeader);
    Inventory inventory;
    forEachRow(path, rows, [&](const CsvRow& r) {
        if (inventory.all().contains(r.cells[0])) throw InvalidDataException("trùng nguyên liệu: " + r.cells[0]);
        inventory.setStock(r.cells[0], parseInt(r.cells[1], "quantity"));
    });
    return inventory;
}

void CsvStorage::loadPromotions(const std::string& path, PromotionFactory& factory) {
    const std::vector<CsvRow> rows = readRows(path, kPromotionsHeader);
    forEachRow(path, rows, [&](const CsvRow& r) {
        const std::vector<std::string>& c = r.cells;
        const long long param1 = c[2].empty() ? 0 : parseLong(c[2], "param1");
        const long long param2 = c[3].empty() ? 0 : parseLong(c[3], "param2");
        factory.add(c[0], c[1], param1, param2, c[4]);
    });
}

void CsvStorage::saveInventory(const std::string& path, const Inventory& inventory) {
    std::ofstream out(path);
    if (!out) throw DataFileException(path, 0, "không mở được file để ghi");
    out << joinCells(kInventoryHeader) << '\n';
    for (const auto& [name, qty] : inventory.all()) out << name << ',' << qty << '\n';
    out.close();
    if (out.fail()) throw DataFileException(path, 0, "ghi file thất bại");
}


static std::string joinIds(const std::vector<std::string>& ids) {
    std::string result;
    for (std::size_t i = 0; i < ids.size(); ++i) {
        checkNoComma(ids[i], "mã bàn");
        result += (i == 0 ? "" : ";") + ids[i];
    }
    return result;
}

SavedSession CsvStorage::loadSession(const std::string& path) {
    SavedSession session;
    std::ifstream probe(path);
    if (!probe) return session;  // Phiên đầu tiên: chưa có dữ liệu đang mở.
    probe.close();

    const std::vector<CsvRow> rows = readRows(path, kSessionHeader);
    forEachRow(path, rows, [&](const CsvRow& row) {
        const std::vector<std::string>& c = row.cells;
        if (c[0] == "META_ORDER") {
            session.nextOrderNumber = parseInt(c[10], "nextOrder");
            if (session.nextOrderNumber < 1) throw InvalidDataException("mã order kế tiếp không hợp lệ");
        } else if (c[0] == "META_TICKET") {
            session.nextTicketNumber = parseInt(c[10], "nextTicket");
            if (session.nextTicketNumber < 1) throw InvalidDataException("mã phiếu bếp kế tiếp không hợp lệ");
        } else if (c[0] == "ORDER") {
            if (c[1].empty() || c[3].empty()) throw InvalidDataException("dòng order thiếu mã hoặc bàn");
            session.orders.push_back({c[1], split(c[3], ';'), {}});
        } else if (c[0] == "LINE") {
            SavedOrder* found = nullptr;
            for (SavedOrder& order : session.orders) {
                if (order.id == c[2]) found = &order;
            }
            if (found == nullptr) throw InvalidDataException("dòng món không thuộc order đã lưu");
            const int quantity = parseInt(c[5], "quantity");
            const long long price = parseLong(c[6], "unitPrice");
            if (c[7] != "0" && c[7] != "1") throw InvalidDataException("trạng thái gửi bếp không hợp lệ");
            found->lines.push_back({c[4], quantity, price, c[7] == "1", c[8]});
        } else if (c[0] == "TICKET") {
            if (c[1].empty() || c[2].empty() || c[3].empty()) throw InvalidDataException("phiếu bếp thiếu dữ liệu");
            session.tickets.push_back({c[1], c[2], split(c[3], ';'), {}});
        } else if (c[0] == "TICKET_LINE") {
            SavedTicket* found = nullptr;
            for (SavedTicket& ticket : session.tickets) {
                if (ticket.id == c[2]) found = &ticket;
            }
            if (found == nullptr) throw InvalidDataException("dòng món không thuộc phiếu bếp đã lưu");
            found->lines.push_back({c[9], parseInt(c[5], "ticket quantity")});
        } else {
            throw InvalidDataException("loại dòng trong session không được hỗ trợ");
        }
    });
    return session;
}

void CsvStorage::saveSession(const std::string& path, const SavedSession& session) {
    std::ofstream out(path);
    if (!out) throw DataFileException(path, 0, "không mở được file phiên làm việc để ghi");
    out << joinCells(kSessionHeader) << '\n';
    out << "META_ORDER,,,,,,,,,," << session.nextOrderNumber << '\n';
    out << "META_TICKET,,,,,,,,,," << session.nextTicketNumber << '\n';

    for (const SavedOrder& order : session.orders) {
        checkNoComma(order.id, "mã order");
        out << "ORDER," << order.id << ",," << joinIds(order.tableIds) << ",,,,,,,\n";
        for (const SavedOrderLine& line : order.lines) {
            checkNoComma(line.itemId, "mã món");
            checkNoComma(line.option, "cỡ đồ uống");
            out << "LINE,," << order.id << ",," << line.itemId << ',' << line.quantity << ','
                << line.unitPrice << ',' << (line.sent ? 1 : 0) << ',' << line.option << ",,\n";
        }
    }

    for (const SavedTicket& ticket : session.tickets) {
        checkNoComma(ticket.id, "mã phiếu bếp");
        checkNoComma(ticket.orderId, "mã order");
        out << "TICKET," << ticket.id << ',' << ticket.orderId << ',' << joinIds(ticket.tableIds)
            << ",,,,,,,\n";
        for (const TicketLine& line : ticket.lines) {
            checkNoComma(line.itemName, "tên món trong phiếu bếp");
            out << "TICKET_LINE,," << ticket.id << ",, ," << line.quantity << ",,,,"
                << line.itemName << ",\n";
        }
    }
    out.close();
    if (out.fail()) throw DataFileException(path, 0, "ghi file phiên làm việc thất bại");
}

void CsvStorage::appendBill(const std::string& path, const Bill& bill) {
    // File đã có dòng tiêu đề chưa? (đọc thử dòng đầu tiên)
    std::ifstream probe(path);
    std::string firstLine;
    const bool needHeader = !(probe && std::getline(probe, firstLine));
    probe.close();

    std::string tables;
    for (std::size_t i = 0; i < bill.tableIds().size(); ++i) tables += (i ? ";" : "") + bill.tableIds()[i];
    checkNoComma(bill.promoCode(), "mã khuyến mãi");

    // Dựng toàn bộ nội dung trong bộ nhớ trước, rồi ghi một lần: lỗi dữ liệu thì chưa ghi gì cả.
    std::ostringstream text;
    if (needHeader) text << joinCells(kBillsHeader) << '\n';
    for (const BillLine& l : bill.lines()) {
        checkNoComma(l.itemId(), "mã món");
        checkNoComma(l.itemName(), "tên món");
        text << bill.id() << ',' << bill.orderId() << ',' << tables << ',' << bill.promoCode() << ','
             << bill.discount().vnd() << ',' << l.itemId() << ',' << l.itemName() << ','
             << l.quantity() << ',' << l.unitPrice().vnd() << '\n';
    }

    std::ofstream out(path, std::ios::app);
    if (!out) throw DataFileException(path, 0, "không mở được file hóa đơn để ghi (thư mục có tồn tại không?)");
    out << text.str();
    out.close();
    if (out.fail()) throw DataFileException(path, 0, "ghi hóa đơn thất bại");
}

std::vector<Bill> CsvStorage::loadBills(const std::string& path) {
    std::ifstream probe(path);
    if (!probe) return {};  // chưa có file = chưa có hóa đơn nào
    probe.close();

    // Mỗi dòng file là một dòng hàng; các dòng cùng billId thuộc cùng một hóa đơn.
    struct PendingBill {
        std::string id, orderId, tables, promo;
        long long discount;
        int firstLine;
        std::vector<BillLine> lines;
    };
    std::vector<PendingBill> pending;

    const std::vector<CsvRow> rows = readRows(path, kBillsHeader);
    forEachRow(path, rows, [&](const CsvRow& r) {
        const std::vector<std::string>& c = r.cells;
        const long long discount = parseLong(c[4], "discount");

        PendingBill* found = nullptr;
        for (PendingBill& p : pending) {
            if (p.id == c[0]) found = &p;
        }
        if (found == nullptr) {
            pending.push_back({c[0], c[1], c[2], c[3], discount, r.line, {}});
            found = &pending.back();
        } else if (found->orderId != c[1] || found->tables != c[2] || found->promo != c[3] ||
                   found->discount != discount) {
            throw InvalidDataException("các dòng của hóa đơn " + c[0] + " không nhất quán");
        }
        found->lines.push_back(BillLine(c[5], c[6], parseInt(c[7], "quantity"), Money(parseLong(c[8], "unitPrice"))));
    });

    std::vector<Bill> bills;
    for (const PendingBill& p : pending) {
        try {
            bills.push_back(Bill(p.id, p.orderId, split(p.tables, ';'), p.lines, p.promo, Money(p.discount)));
        } catch (const std::exception& e) {
            throw DataFileException(path, p.firstLine, e.what());
        }
    }
    return bills;
}
