// Unit test cho Table (máy trạng thái) và TableManager.
#include <cassert>
#include <iostream>
#include <stdexcept>

#include "Exceptions.h"
#include "Table.h"

using namespace pos;

// Free -> Occupied -> Merged -> Free
void test_table_valid_state_transitions() {
    Table t("T1", 4);
    assert(t.status() == TableStatus::Free);
    t.occupy();
    assert(t.status() == TableStatus::Occupied);
    t.markMerged();
    assert(t.status() == TableStatus::Merged);
    t.release();
    assert(t.status() == TableStatus::Free);

    std::cout << "  [PASS] Test table valid state transitions\n";
}

// Chuyển trạng thái sai phải ném exception và KHÔNG làm đổi trạng thái.
void test_table_invalid_transitions() {
    Table t("T1", 4);

    try {
        t.release();  // đang Free
        assert(false);
    } catch (const InvalidOrderException&) {
    }
    try {
        t.markMerged();  // chưa Occupied
        assert(false);
    } catch (const InvalidOrderException&) {
    }

    t.occupy();
    try {
        t.occupy();  // đã Occupied
        assert(false);
    } catch (const TableOccupiedException&) {
    }

    t.markMerged();
    try {
        t.occupy();  // đã Merged cũng không mở lại được
        assert(false);
    } catch (const TableOccupiedException&) {
    }
    try {
        t.markMerged();  // gộp lần hai
        assert(false);
    } catch (const InvalidOrderException&) {
    }
    assert(t.status() == TableStatus::Merged);  // trạng thái không đổi sau các lần lỗi

    std::cout << "  [PASS] Test table invalid transitions\n";
}

// Bất biến: số chỗ trong [1,20], mã không rỗng.
void test_table_constructor_validates_invariants() {
    Table ok1("T", 1);    // biên dưới
    Table ok2("T", 20);   // biên trên
    assert(ok1.seats() == 1);
    assert(ok2.seats() == 20);

    try {
        Table bad("T", 0);
        (void)bad;
        assert(false);
    } catch (const InvalidDataException&) {
    }
    try {
        Table bad("T", 21);
        (void)bad;
        assert(false);
    } catch (const InvalidDataException&) {
    }
    try {
        Table bad("", 4);
        (void)bad;
        assert(false);
    } catch (const InvalidDataException&) {
    }

    std::cout << "  [PASS] Test table constructor validates invariants\n";
}

void test_table_manager_add_get_duplicate() {
    TableManager m;
    m.add(Table("T1", 2));
    assert(m.get("T1").seats() == 2);

    try {
        m.add(Table("T1", 4));  // trùng mã
        assert(false);
    } catch (const DuplicateEntryException&) {
    }
    assert(m.get("T1").seats() == 2);  // bàn cũ không bị ghi đè

    try {
        m.get("T9");
        assert(false);
    } catch (const NotFoundException&) {
    }

    std::cout << "  [PASS] Test table manager add, get, duplicate\n";
}

// findFreeTables: lọc bàn Free đủ chỗ, sắp theo số chỗ tăng dần rồi theo mã.
void test_find_free_tables_filters_and_sorts() {
    TableManager m;
    m.add(Table("T1", 6));
    m.add(Table("T2", 2));
    m.add(Table("T3", 4));
    m.add(Table("T4", 4));
    m.get("T3").occupy();

    const auto free4 = m.findFreeTables(4);
    assert(free4.size() == 2);
    assert(free4[0]->id() == "T4");  // 4 chỗ đứng trước 6 chỗ
    assert(free4[1]->id() == "T1");
    assert(m.findFreeTables(1).size() == 3);  // T3 đang dùng nên bị loại
    assert(m.findFreeTables(7).empty());      // biên: không bàn nào đủ chỗ

    std::cout << "  [PASS] Test find free tables filters and sorts\n";
}

int main() {
    std::cout << "== test_table\n";
    test_table_valid_state_transitions();
    test_table_invalid_transitions();
    test_table_constructor_validates_invariants();
    test_table_manager_add_get_duplicate();
    test_find_free_tables_filters_and_sorts();
    std::cout << "  => TAT CA TEST TABLE DAT\n";
    return 0;
}
