#include "CsvStorage.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>

#include "Exceptions.h"
#include "StringUtil.h"

namespace pos {

namespace fs = std::filesystem;

namespace {

const std::vector<std::string> kMenuHeader{"type", "id", "name", "price", "attr1", "attr2", "ingredients"};
const std::vector<std::string> kTablesHeader{"id", "seats"};
const std::vector<std::string> kInventoryHeader{"name", "quantity"};
const std::vector<std::string> kPromotionsHeader{"type", "code", "param1", "param2", "itemId"};
const std::vector<std::string> kBillsHeader{"billId", "timestamp", "orderId", "tables", "promo",
                                            "discount", "itemId", "itemName", "quantity", "unitPrice"};

std::string joinCells(const std::vector<std::string>& cells) {
    std::string text;
    for (std::size_t i = 0; i < cells.size(); ++i) text += (i ? "," : "") + cells[i];
    return text;
}

int toInt(std::int64_t v, const char* field) {
    if (v < -2000000000 || v > 2000000000) throw InvalidDataException(std::string("giá trị ngoài miền: ") + field);
    return static_cast<int>(v);
}

// Chạy `action` cho từng dòng; mọi exception khác DataFileException được bọc lại kèm đường dẫn + số dòng.
template <typename Action>
void forEachRow(const std::string& path, const std::vector<CsvRow>& rows, Action action) {
    for (const CsvRow& row : rows) {
        try {
            action(row);
        } catch (const DataFileException&) {
            throw;
        } catch (const std::exception& e) {
            throw DataFileException(path, row.line, e.what());
        }
    }
}

void checkNoComma(const std::string& value, const char* field) {
    if (value.find(',') != std::string::npos || value.find('\n') != std::string::npos) {
        throw InvalidDataException(std::string("trường ") + field + " không được chứa dấu phẩy/xuống dòng");
    }
}

}  // namespace

std::vector<CsvRow> CsvStorage::readRows(const std::string& path, const std::vector<std::string>& expectedHeader) {
    std::ifstream in(path);  // RAII: tự đóng khi ra khỏi hàm (kể cả khi ném)
    if (!in) throw DataFileException(path, 0, "không mở được file để đọc");

    std::vector<CsvRow> rows;
    std::string raw;
    std::size_t lineNo = 0;
    bool headerSeen = false;
    while (std::getline(in, raw)) {
        ++lineNo;
        if (!raw.empty() && raw.back() == '\r') raw.pop_back();
        const std::string text = util::trim(raw);
        if (text.empty() || text.front() == '#') continue;

        std::vector<std::string> cells = util::split(raw, ',');
        for (auto& c : cells) c = util::trim(c);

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
        rows.push_back({lineNo, std::move(cells)});
    }
    if (in.bad()) throw DataFileException(path, lineNo, "lỗi đọc file");
    if (!headerSeen) throw DataFileException(path, 0, "file rỗng, thiếu dòng tiêu đề");
    return rows;
}

Menu CsvStorage::loadMenu(const std::string& path, const MenuItemFactory& factory) {
    const auto rows = readRows(path, kMenuHeader);
    Menu menu;
    forEachRow(path, rows, [&](const CsvRow& r) {
        const auto& c = r.cells;
        menu.add(factory.create({c[0], c[1], c[2], c[3], c[4], c[5], c[6]}, menu));
    });
    return menu;
}

TableManager CsvStorage::loadTables(const std::string& path) {
    const auto rows = readRows(path, kTablesHeader);
    TableManager tables;
    forEachRow(path, rows, [&](const CsvRow& r) {
        tables.add(Table(r.cells[0], toInt(util::parseInt(r.cells[1], "seats"), "seats")));
    });
    return tables;
}

Inventory CsvStorage::loadInventory(const std::string& path) {
    const auto rows = readRows(path, kInventoryHeader);
    Inventory inventory;
    std::map<std::string, std::size_t> seen;
    forEachRow(path, rows, [&](const CsvRow& r) {
        if (seen.contains(r.cells[0])) throw DuplicateEntryException("nguyên liệu", r.cells[0]);
        seen[r.cells[0]] = r.line;
        inventory.setStock(r.cells[0], toInt(util::parseInt(r.cells[1], "quantity"), "quantity"));
    });
    return inventory;
}

void CsvStorage::loadPromotions(const std::string& path, PromotionFactory& factory) {
    const auto rows = readRows(path, kPromotionsHeader);
    forEachRow(path, rows, [&](const CsvRow& r) {
        PromotionSpec spec;
        spec.type = r.cells[0];
        spec.code = r.cells[1];
        spec.param1 = r.cells[2].empty() ? 0 : util::parseInt(r.cells[2], "param1");
        spec.param2 = r.cells[3].empty() ? 0 : util::parseInt(r.cells[3], "param2");
        spec.itemId = r.cells[4];
        factory.addDefinition(std::move(spec));
    });
}

void CsvStorage::saveInventory(const std::string& path, const Inventory& inventory) {
    const std::string tmpPath = path + ".tmp";
    {
        std::ofstream out(tmpPath, std::ios::trunc);
        if (!out) throw DataFileException(tmpPath, 0, "không tạo được file tạm");
        out << joinCells(kInventoryHeader) << '\n';
        for (const auto& [name, qty] : inventory.all()) out << name << ',' << qty << '\n';
        out.flush();
        if (!out) {
            out.close();
            std::error_code ignore;
            fs::remove(tmpPath, ignore);
            throw DataFileException(tmpPath, 0, "ghi file tạm thất bại");
        }
    }  // đóng file trước khi đổi tên
    std::error_code ec;
    fs::rename(tmpPath, path, ec);
    if (ec) {
        std::error_code ignore;
        fs::remove(tmpPath, ignore);
        throw DataFileException(path, 0, "không thay được file cũ bằng bản mới: " + ec.message());
    }
}

void CsvStorage::appendBill(const std::string& path, const Bill& bill) {
    std::error_code ec;
    const bool needHeader = !fs::exists(path, ec) || fs::file_size(path, ec) == 0;

    std::ostringstream text;  // dựng toàn bộ nội dung trước để ghi một lần (tránh hóa đơn ghi dở)
    if (needHeader) text << joinCells(kBillsHeader) << '\n';
    std::string tables;
    for (std::size_t i = 0; i < bill.tableIds().size(); ++i) tables += (i ? ";" : "") + bill.tableIds()[i];
    for (const BillLine& l : bill.lines()) {
        for (const std::string* field : std::initializer_list<const std::string*>{&bill.id(), &bill.timestamp(), &bill.orderId(), &tables, &bill.promoCode(),
                                         &l.itemId(), &l.itemName()}) {
            checkNoComma(*field, "hóa đơn");
        }
        text << bill.id() << ',' << bill.timestamp() << ',' << bill.orderId() << ',' << tables << ','
             << bill.promoCode() << ',' << bill.discount().vnd() << ',' << l.itemId() << ',' << l.itemName() << ','
             << l.quantity() << ',' << l.unitPrice().vnd() << '\n';
    }
    std::ofstream out(path, std::ios::app);
    if (!out) throw DataFileException(path, 0, "không mở được file hóa đơn để ghi");
    out << text.str();
    out.flush();
    if (!out) throw DataFileException(path, 0, "ghi hóa đơn thất bại");
}

std::vector<Bill> CsvStorage::loadBills(const std::string& path) {
    std::error_code ec;
    if (!fs::exists(path, ec)) return {};

    struct Pending {
        std::size_t firstLine;
        std::string timestamp, orderId, tables, promo;
        std::int64_t discount;
        std::vector<BillLine> lines;
    };
    std::vector<std::string> order;
    std::map<std::string, Pending> pending;

    const auto rows = readRows(path, kBillsHeader);
    forEachRow(path, rows, [&](const CsvRow& r) {
        const auto& c = r.cells;
        const std::int64_t discount = util::parseInt(c[5], "discount");
        auto it = pending.find(c[0]);
        if (it == pending.end()) {
            order.push_back(c[0]);
            it = pending.emplace(c[0], Pending{r.line, c[1], c[2], c[3], c[4], discount, {}}).first;
        } else if (it->second.timestamp != c[1] || it->second.orderId != c[2] || it->second.tables != c[3] ||
                   it->second.promo != c[4] || it->second.discount != discount) {
            throw InvalidDataException("các dòng của hóa đơn " + c[0] + " không nhất quán");
        }
        it->second.lines.emplace_back(c[6], c[7], toInt(util::parseInt(c[8], "quantity"), "quantity"),
                                      Money(util::parseInt(c[9], "unitPrice")));
    });

    std::vector<Bill> bills;
    for (const std::string& id : order) {
        Pending& p = pending.at(id);
        try {
            bills.emplace_back(id, p.timestamp, p.orderId, util::split(p.tables, ';'), std::move(p.lines), p.promo,
                               Money(p.discount));
        } catch (const std::exception& e) {
            throw DataFileException(path, p.firstLine, e.what());
        }
    }
    return bills;
}

}  // namespace pos
