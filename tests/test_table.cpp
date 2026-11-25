#include "test_utils.hpp"

int main() {
    TableManager tables = makeTables();
    tables.get("T01").occupy();

    bool caught = false;
    try { tables.get("T01").occupy(); }
    catch (const TableOccupiedException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "khong mo lai ban dang duoc su dung");

    caught = false;
    try { tables.get("T02").release(); }
    catch (const InvalidOrderException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "khong giai phong ban dang trong");

    caught = false;
    try { tables.get("T02").markMerged(); }
    catch (const InvalidOrderException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "khong danh dau gop ban dang trong");

    caught = false;
    try { tables.get("T99"); }
    catch (const NotFoundException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "tim ban khong ton tai");

    caught = false;
    try { tables.add(Table("T01", 4)); }
    catch (const InvalidDataException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "khong them ban trung ma");

    caught = false;
    try { Table invalid("T9", 50); }
    catch (const InvalidDataException&) { caught = true; }
    catch (const std::exception&) {}
    check(caught, "so cho ban phai trong mien hop le");

    const auto freeTables = tables.findFreeTables(3);
    check(freeTables.size() == 2, "tim duoc 2 ban trong co it nhat 3 cho");
    check(freeTables.size() == 2 && freeTables[0]->id() == "T03" && freeTables[1]->id() == "T04",
          "ban trong du cho duoc sap xep theo so cho");
    return finishTest("test_table");
}
