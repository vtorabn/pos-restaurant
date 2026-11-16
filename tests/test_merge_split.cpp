// Unit test cho UC4 - gộp bàn / tách bàn (OrderService::mergeTables, splitLines).
#include <cassert>
#include <initializer_list>
#include <iostream>
#include <string>

#include "Exceptions.h"
#include "test_utils.hpp"

using namespace pos;
using pos_test::Fixture;
using pos_test::snapshot;

namespace {
// Ảnh chụp toàn bộ trạng thái (mọi bàn + order của các bàn đã cho + số order mở) để so sánh trước/sau.
std::string world(Fixture& f, std::initializer_list<const char*> tableIds) {
    std::string s = snapshot(f.tables) + "#";
    for (const char* t : tableIds) {
        try {
            s += snapshot(f.orders.orderOf(t)) + "#";
        } catch (const PosException&) {
            s += "(none)#";  // bàn chưa mở / không có order
        }
    }
    s += std::to_string(f.orders.openOrderCount());
    return s;
}
}  // namespace

// ---------------- Gộp bàn ----------------
void test_merge_success() {
    Fixture f;
    f.orders.openTable("T01");
    f.orders.openTable("T02");
    f.orders.addItem("T01", "F01", 1);
    f.orders.addItem("T02", "F01", 2);
    f.orders.addItem("T02", "D01", 1);

    f.orders.mergeTables("T02", "T01");
    assert(f.tables.get("T02").status() == TableStatus::Merged);
    assert(f.tables.get("T01").status() == TableStatus::Occupied);

    const Order& merged = f.orders.orderOf("T01");
    assert(merged.lines().size() == 2);
    assert(merged.lines()[0].quantity() == 3);  // F01: 1 + 2 gộp dòng
    assert(merged.tableIds().size() == 2);
    assert(f.orders.orderOf("T02").id() == merged.id());  // bàn đã gộp trỏ về order đích
    assert(f.orders.openOrderCount() == 1);

    std::cout << "  [PASS] Test merge success\n";
}

// Gộp thất bại ở bất kỳ lý do nào: mọi đối tượng giữ nguyên.
void test_merge_failures_keep_everything_unchanged() {
    Fixture f;
    f.orders.openTable("T01");
    f.orders.openTable("T02");
    f.orders.addItem("T01", "F01", 90);
    f.orders.addItem("T02", "F01", 20);  // 90 + 20 = 110 > 99 => gộp lỗi giữa chừng
    const std::string before = world(f, {"T01", "T02", "T03"});

    try { f.orders.mergeTables("T02", "T01"); assert(false); } catch (const InvalidOrderException&) {}  // vượt 99
    assert(world(f, {"T01", "T02", "T03"}) == before);

    try { f.orders.mergeTables("T03", "T01"); assert(false); } catch (const InvalidOrderException&) {}  // nguồn đang Trống
    try { f.orders.mergeTables("T01", "T03"); assert(false); } catch (const InvalidOrderException&) {}  // đích đang Trống
    try { f.orders.mergeTables("T01", "T01"); assert(false); } catch (const InvalidOrderException&) {}  // tự gộp
    try { f.orders.mergeTables("T01", "T99"); assert(false); } catch (const NotFoundException&) {}      // bàn không có

    assert(world(f, {"T01", "T02", "T03"}) == before);  // sau mọi lần lỗi vẫn y nguyên

    std::cout << "  [PASS] Test merge failures keep everything unchanged\n";
}

void test_merge_preserves_sent_flags() {
    Fixture f;
    f.orders.openTable("T01");
    f.orders.openTable("T02");
    f.orders.addItem("T02", "D01", 1);
    f.kitchen.submit(f.orders.orderOf("T02"));  // dòng của T02 đã gửi bếp
    f.orders.addItem("T01", "D01", 1);          // dòng của T01 chưa gửi

    f.orders.mergeTables("T02", "T01");
    const Order& o = f.orders.orderOf("T01");
    assert(o.lines().size() == 2);  // không gộp dòng đã gửi với dòng chưa gửi
    assert(o.unsentLines().size() == 1);

    std::cout << "  [PASS] Test merge preserves sent flags\n";
}

void test_cannot_merge_merged_table_but_chain_merge_works() {
    Fixture f;
    f.orders.openTable("T01");
    f.orders.openTable("T02");
    f.orders.openTable("T03");
    f.orders.addItem("T01", "D01", 1);
    f.orders.addItem("T02", "D01", 1);
    f.orders.addItem("T03", "F01", 1);

    f.orders.mergeTables("T02", "T01");  // T02 -> T01
    try {
        f.orders.mergeTables("T02", "T03");  // T02 đã Merged
        assert(false);
    } catch (const InvalidOrderException&) {
    }

    f.orders.mergeTables("T01", "T03");  // nhóm {T01,T02} -> T03
    const std::string id = f.orders.orderOf("T03").id();
    assert(f.orders.orderOf("T01").id() == id);
    assert(f.orders.orderOf("T02").id() == id);  // cả ba bàn cùng trỏ về một order
    assert(f.orders.orderOf("T03").tableIds().size() == 3);
    assert(f.orders.openOrderCount() == 1);

    std::cout << "  [PASS] Test cannot merge merged table but chain merge works\n";
}

// ---------------- Tách bàn ----------------
void test_split_success() {
    Fixture f;
    f.orders.openTable("T01");
    f.orders.addItem("T01", "F01", 2);
    f.orders.addItem("T01", "D01", 3);

    f.orders.splitLines("T01", "T02", {"D01"});
    assert(f.tables.get("T02").status() == TableStatus::Occupied);
    assert(f.orders.orderOf("T01").lines().size() == 1);
    assert(f.orders.orderOf("T02").lines().size() == 1);
    assert(f.orders.orderOf("T02").lines()[0].quantity() == 3);
    assert(f.orders.orderOf("T01").id() != f.orders.orderOf("T02").id());

    std::cout << "  [PASS] Test split success\n";
}

void test_split_failures_keep_everything_unchanged() {
    Fixture f;
    f.orders.openTable("T01");
    f.orders.openTable("T02");
    f.orders.addItem("T01", "F01", 2);
    f.orders.addItem("T01", "D01", 1);
    const std::string before = world(f, {"T01", "T02", "T03"});

    try { f.orders.splitLines("T01", "T02", {"D01"}); assert(false); }
    catch (const TableOccupiedException&) {}   // bàn đích đang dùng
    try { f.orders.splitLines("T01", "T03", {"ZZZ"}); assert(false); }
    catch (const NotFoundException&) {}        // món không có
    try { f.orders.splitLines("T01", "T03", {"D01", "ZZZ"}); assert(false); }
    catch (const NotFoundException&) {}        // một món hợp lệ, một món sai
    try { f.orders.splitLines("T01", "T03", {"F01", "D01"}); assert(false); }
    catch (const InvalidOrderException&) {}    // tách hết món
    try { f.orders.splitLines("T01", "T03", {}); assert(false); }
    catch (const InvalidOrderException&) {}    // danh sách rỗng
    try { f.orders.splitLines("T01", "T01", {"D01"}); assert(false); }
    catch (const InvalidOrderException&) {}    // tách sang chính nó
    try { f.orders.splitLines("T03", "T04", {"D01"}); assert(false); }
    catch (const InvalidOrderException&) {}    // nguồn đang Trống
    try { f.orders.splitLines("T01", "T99", {"D01"}); assert(false); }
    catch (const NotFoundException&) {}        // bàn đích không có

    assert(world(f, {"T01", "T02", "T03"}) == before);

    std::cout << "  [PASS] Test split failures keep everything unchanged\n";
}

void test_split_then_next_order_id_is_consistent() {
    Fixture f;
    f.orders.openTable("T01");  // O0001
    f.orders.addItem("T01", "F01", 1);
    f.orders.addItem("T01", "D01", 1);
    f.orders.splitLines("T01", "T02", {"D01"});  // O0002
    assert(f.orders.orderOf("T02").id() == "O0002");
    assert(f.orders.openTable("T03").id() == "O0003");

    std::cout << "  [PASS] Test split then next order id is consistent\n";
}

void test_merged_table_cannot_be_split_source() {
    Fixture f;
    f.orders.openTable("T01");
    f.orders.openTable("T02");
    f.orders.addItem("T01", "F01", 1);
    f.orders.addItem("T02", "D01", 1);
    f.orders.mergeTables("T02", "T01");

    try {
        f.orders.splitLines("T02", "T03", {"D01"});
        assert(false);
    } catch (const InvalidOrderException&) {
    }

    std::cout << "  [PASS] Test merged table cannot be split source\n";
}

int main() {
    std::cout << "== test_merge_split\n";
    test_merge_success();
    test_merge_failures_keep_everything_unchanged();
    test_merge_preserves_sent_flags();
    test_cannot_merge_merged_table_but_chain_merge_works();
    test_split_success();
    test_split_failures_keep_everything_unchanged();
    test_split_then_next_order_id_is_consistent();
    test_merged_table_cannot_be_split_source();
    std::cout << "  => TAT CA TEST MERGE/SPLIT DAT\n";
    return 0;
}
