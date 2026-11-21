// Unit test cho UC3 - gửi bếp (KitchenService) + mẫu Observer + Chef.
#include <cassert>
#include <iostream>
#include <memory>
#include <string>

#include "Exceptions.h"
#include "Staff.h"
#include "test_utils.hpp"

using namespace pos;
using pos_test::Fixture;

namespace {
// Observer đếm số lần được thông báo.
struct CountingObserver final : IOrderObserver {
    int calls = 0;
    std::string lastTicket;
    void onTicketSent(const KitchenTicket& t) override {
        ++calls;
        lastTicket = t.id();
    }
};

// Observer luôn ném lỗi (giả lập ghi log thất bại).
struct ThrowingObserver final : IOrderObserver {
    void onTicketSent(const KitchenTicket&) override { throw DataFileException("log.txt", 0, "dia day"); }
};
}  // namespace

void test_submit_success_updates_order_inventory_and_notifies() {
    Fixture f;
    CountingObserver obs;
    f.kitchen.attach(&obs);
    f.orders.openTable("T01");
    f.orders.addItem("T01", "F01", 2);  // banh pho 2, thit bo 2
    f.orders.addItem("T01", "D01", 1);  // tra 1

    const KitchenTicket t = f.kitchen.submit(f.orders.orderOf("T01"));
    assert(t.id() == "K0001");
    assert(t.lines().size() == 2);
    assert(f.inventory.stock("banh pho") == 8);
    assert(f.inventory.stock("thit bo") == 8);
    assert(f.inventory.stock("tra") == 49);
    assert(f.orders.orderOf("T01").allLinesSent());
    assert(obs.calls == 1);
    assert(obs.lastTicket == "K0001");

    std::cout << "  [PASS] Test submit success updates order, inventory and notifies\n";
}

// Combo trừ nguyên liệu gộp từ các thành phần, nhân với số lượng.
void test_combo_consumes_aggregated_ingredients() {
    Fixture f;
    f.orders.openTable("T01");
    f.orders.addItem("T01", "C01", 2);  // mỗi combo: banh pho, thit bo, ca phe, sua
    f.kitchen.submit(f.orders.orderOf("T01"));

    assert(f.inventory.stock("banh pho") == 8);
    assert(f.inventory.stock("thit bo") == 8);
    assert(f.inventory.stock("ca phe") == 8);
    assert(f.inventory.stock("sua") == 8);

    std::cout << "  [PASS] Test combo consumes aggregated ingredients\n";
}

void test_second_submit_sends_only_new_lines() {
    Fixture f;
    f.orders.openTable("T01");
    f.orders.addItem("T01", "F01", 1);
    f.kitchen.submit(f.orders.orderOf("T01"));

    try {
        f.kitchen.submit(f.orders.orderOf("T01"));  // không còn món mới
        assert(false);
    } catch (const InvalidOrderException&) {
    }

    f.orders.addItem("T01", "D01", 2);
    const KitchenTicket t2 = f.kitchen.submit(f.orders.orderOf("T01"));
    assert(t2.lines().size() == 1);               // chỉ món mới
    assert(f.inventory.stock("banh pho") == 9);   // F01 không bị trừ lần hai
    assert(f.kitchen.ticketsIssued() == 2);

    std::cout << "  [PASS] Test second submit sends only new lines\n";
}

// Thiếu nguyên liệu: kho, order, observer, số phiếu đều giữ nguyên.
void test_failure_out_of_ingredient_changes_nothing() {
    Fixture f;
    CountingObserver obs;
    f.kitchen.attach(&obs);
    f.orders.openTable("T01");
    f.orders.addItem("T01", "F01", 1);
    f.orders.addItem("T01", "F03", 4);  // ga chỉ còn 3 => thiếu

    const std::string orderBefore = pos_test::snapshot(f.orders.orderOf("T01"));
    const auto invBefore = f.inventory.all();

    try {
        f.kitchen.submit(f.orders.orderOf("T01"));
        assert(false);
    } catch (const OutOfIngredientException& e) {
        assert(e.ingredient() == "ga");
    }

    assert(pos_test::snapshot(f.orders.orderOf("T01")) == orderBefore);  // không dòng nào bị đánh dấu đã gửi
    assert(f.inventory.all() == invBefore);                              // kho nguyên vẹn (kể cả "banh pho")
    assert(obs.calls == 0);                                              // không phát sự kiện
    assert(f.kitchen.ticketsIssued() == 0);                              // số phiếu không bị "đốt"

    // Sửa order (bớt số lượng gà) thì gửi được.
    f.orders.removeLine("T01", "F03");
    f.orders.addItem("T01", "F03", 3);
    f.kitchen.submit(f.orders.orderOf("T01"));
    assert(f.inventory.stock("ga") == 0);

    std::cout << "  [PASS] Test failure out of ingredient changes nothing\n";
}

// Observer lỗi bị cô lập: không hoàn tác nghiệp vụ, observer sau vẫn nhận được.
void test_observer_failure_is_isolated() {
    Fixture f;
    ThrowingObserver bad;
    CountingObserver good;
    f.kitchen.attach(&bad);
    f.kitchen.attach(&good);
    f.orders.openTable("T01");
    f.orders.addItem("T01", "F01", 1);

    f.kitchen.submit(f.orders.orderOf("T01"));  // không được ném ra ngoài
    assert(good.calls == 1);
    assert(f.kitchen.lastObserverErrors().size() == 1);
    assert(f.orders.orderOf("T01").allLinesSent());  // nghiệp vụ đã commit
    assert(f.inventory.stock("banh pho") == 9);

    std::cout << "  [PASS] Test observer failure is isolated\n";
}

void test_attach_detach_rules() {
    Fixture f;
    CountingObserver obs;
    try {
        f.kitchen.attach(nullptr);
        assert(false);
    } catch (const InvalidDataException&) {
    }

    f.kitchen.attach(&obs);
    f.kitchen.attach(&obs);  // gắn trùng: bị bỏ qua
    f.orders.openTable("T01");
    f.orders.addItem("T01", "D01", 1);
    f.kitchen.submit(f.orders.orderOf("T01"));
    assert(obs.calls == 1);  // chỉ một lần dù attach hai lần

    f.kitchen.detach(&obs);
    f.orders.addItem("T01", "D01", 1);
    f.kitchen.submit(f.orders.orderOf("T01"));
    assert(obs.calls == 1);  // đã gỡ nên không nhận nữa

    std::cout << "  [PASS] Test attach and detach rules\n";
}

void test_submit_rejects_paid_order() {
    Fixture f;
    f.orders.openTable("T01");
    f.orders.addItem("T01", "D01", 1);
    Order copy = f.orders.orderOf("T01");
    copy.markPaid();

    try {
        f.kitchen.submit(copy);
        assert(false);
    } catch (const InvalidOrderException&) {
    }

    std::cout << "  [PASS] Test submit rejects paid order\n";
}

// Chef vừa là Staff vừa là IOrderObserver; nhận phiếu theo thứ tự FIFO.
void test_chef_receives_tickets_fifo() {
    Fixture f;
    auto chef = std::make_unique<Chef>("C1", "Hung");
    f.kitchen.attach(chef.get());
    f.orders.openTable("T01");
    f.orders.addItem("T01", "D01", 1);
    f.kitchen.submit(f.orders.orderOf("T01"));
    f.orders.addItem("T01", "D01", 2);
    f.kitchen.submit(f.orders.orderOf("T01"));

    assert(chef->pendingCount() == 2);
    assert(chef->takeNext().id() == "K0001");
    assert(chef->takeNext().id() == "K0002");
    assert(!chef->hasTickets());

    try { chef->takeNext(); assert(false); } catch (const NotFoundException&) {}
    try { chef->peekNext(); assert(false); } catch (const NotFoundException&) {}

    f.kitchen.detach(chef.get());

    std::cout << "  [PASS] Test chef receives tickets FIFO\n";
}

int main() {
    std::cout << "== test_kitchen\n";
    test_submit_success_updates_order_inventory_and_notifies();
    test_combo_consumes_aggregated_ingredients();
    test_second_submit_sends_only_new_lines();
    test_failure_out_of_ingredient_changes_nothing();
    test_observer_failure_is_isolated();
    test_attach_detach_rules();
    test_submit_rejects_paid_order();
    test_chef_receives_tickets_fifo();
    std::cout << "  => TAT CA TEST KITCHEN DAT\n";
    return 0;
}
