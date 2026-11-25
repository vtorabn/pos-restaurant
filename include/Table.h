#pragma once
#include <map>
#include <string>
#include <vector>

enum class TableStatus { Free, Occupied, Merged };
std::string toString(TableStatus status);

// Bàn: đóng gói trạng thái; chỉ đổi trạng thái qua các phương thức kiểm tra chuyển đổi (Bài 3).
//   Free --occupy--> Occupied --markMerged--> Merged
//   Occupied/Merged --release--> Free
class Table {
public:
    Table(std::string id, int seats);  // seats trong [1,20]
    const std::string& id() const { return id_; }
    int seats() const { return seats_; }
    TableStatus status() const { return status_; }

    void occupy();       // chỉ từ Free, ngược lại TableOccupiedException
    void release();      // từ Free -> InvalidOrderException
    void markMerged();   // chỉ từ Occupied, ngược lại InvalidOrderException

private:
    std::string id_;
    int seats_;
    TableStatus status_ = TableStatus::Free;
};

class TableManager {
public:
    Table& add(const Table& table);               // trùng mã -> InvalidDataException
    Table& get(const std::string& id);            // NotFoundException
    const Table& get(const std::string& id) const;
    const std::map<std::string, Table>& all() const { return tables_; }
    // Bàn Free có >= minSeats chỗ; sắp theo số chỗ tăng dần, rồi theo mã.
    std::vector<const Table*> findFreeTables(int minSeats) const;

private:
    std::map<std::string, Table> tables_;
};
