// Unit test cho Staff -> Waiter / Chef (đa hình, hàm hủy ảo, đa kế thừa giao diện).
#include <cassert>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "Exceptions.h"
#include "Staff.h"

using namespace pos;

namespace {
// Lớp con "thăm dò" để chứng minh hàm hủy ảo của Staff.
struct Probe final : Staff {
    static inline int alive = 0;
    Probe() : Staff("P", "probe") { ++alive; }
    ~Probe() override { --alive; }
    std::string role() const override { return "Probe"; }
};
}  // namespace

void test_polymorphic_staff_container() {
    std::vector<std::unique_ptr<Staff>> staff;
    staff.push_back(std::make_unique<Waiter>("W1", "Lan"));
    staff.push_back(std::make_unique<Chef>("C1", "Hung"));

    assert(staff[0]->role() == "Phục vụ");
    assert(staff[1]->role() == "Đầu bếp");
    assert(staff[1]->describe().find("phiếu chờ: 0") != std::string::npos);  // Chef::describe() override

    std::cout << "  [PASS] Test polymorphic staff container\n";
}

// Chỉ Chef cài IOrderObserver nên dynamic_cast chỉ thành công với Chef.
void test_dynamic_cast_finds_observer_role() {
    std::vector<std::unique_ptr<Staff>> staff;
    staff.push_back(std::make_unique<Waiter>("W1", "Lan"));
    staff.push_back(std::make_unique<Chef>("C1", "Hung"));

    int observers = 0;
    for (const auto& s : staff) {
        if (dynamic_cast<IOrderObserver*>(s.get()) != nullptr) ++observers;
    }
    assert(observers == 1);

    std::cout << "  [PASS] Test dynamic_cast finds observer role\n";
}

void test_virtual_destructor_through_base_pointer() {
    assert(Probe::alive == 0);
    {
        std::vector<std::unique_ptr<Staff>> staff;
        staff.push_back(std::make_unique<Probe>());
        assert(Probe::alive == 1);
    }
    assert(Probe::alive == 0);

    std::cout << "  [PASS] Test virtual destructor through base pointer\n";
}

void test_waiter_assign_table() {
    Waiter w("W1", "Lan");
    w.assignTable("T01");
    w.assignTable("T01");  // trùng: bỏ qua
    w.assignTable("T02");
    assert(w.tables().size() == 2);

    try {
        w.assignTable(" ");  // mã bàn rỗng
        assert(false);
    } catch (const InvalidDataException&) {
    }

    std::cout << "  [PASS] Test waiter assign table\n";
}

void test_staff_requires_id_and_name() {
    try { Waiter("", "Lan"); assert(false); } catch (const InvalidDataException&) {}
    try { Chef("C1", "  "); assert(false); } catch (const InvalidDataException&) {}

    std::cout << "  [PASS] Test staff requires id and name\n";
}

int main() {
    std::cout << "== test_staff\n";
    test_polymorphic_staff_container();
    test_dynamic_cast_finds_observer_role();
    test_virtual_destructor_through_base_pointer();
    test_waiter_assign_table();
    test_staff_requires_id_and_name();
    std::cout << "  => TAT CA TEST STAFF DAT\n";
    return 0;
}
