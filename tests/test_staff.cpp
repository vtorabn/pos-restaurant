#include "test_utils.hpp"

int main() {
    Waiter waiter("W01", "Lan");
    waiter.assignTable("T01");
    waiter.assignTable("T02");
    waiter.assignTable("T01");
    check(waiter.tables().size() == 2, "Waiter khong luu trung ban phu trach");
    check(waiter.role() == "Phục vụ", "Waiter tra ve vai tro phuc vu");

    Chef chef("C01", "Hung");
    check(!chef.hasTickets(), "Chef ban dau chua co phieu");
    KitchenTicket first("K0001", "O01", {"T01"}, {{"Pho bo", 1}});
    KitchenTicket second("K0002", "O02", {"T02"}, {{"Bun cha", 2}});
    chef.onTicketSent(first);
    chef.onTicketSent(second);
    check(chef.pendingCount() == 2 && chef.peekNext().id() == "K0001", "Chef nhan phieu vao cuoi hang doi");
    check(chef.takeNext().id() == "K0001" && chef.takeNext().id() == "K0002", "Chef lay phieu theo FIFO");

    bool caught = false;
    try { chef.takeNext(); }
    catch (const NotFoundException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "Chef bao loi khi lay phieu tu hang doi rong");

    std::vector<std::unique_ptr<Staff>> staff;
    staff.push_back(std::make_unique<Waiter>("W02", "Minh"));
    staff.push_back(std::make_unique<Chef>("C02", "Nam"));
    check(staff[0]->role() == "Phục vụ" && staff[1]->role() == "Đầu bếp", "role duoc goi da hinh qua Staff");
    return finishTest("test_staff");
}
