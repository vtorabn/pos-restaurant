#include "Table.h"

#include <algorithm>

#include "Exceptions.h"
#include "StringUtil.h"

std::string toString(TableStatus status) {
    switch (status) {
        case TableStatus::Free: return "Trống";
        case TableStatus::Occupied: return "Đang dùng";
        case TableStatus::Merged: return "Đã gộp";
    }
    return "?";
}

Table::Table(std::string id, int seats) : id_(std::move(id)), seats_(seats) {
    if (trim(id_).empty()) throw InvalidDataException("mã bàn rỗng");
    if (seats_ < 1 || seats_ > 20) throw InvalidDataException("số chỗ của bàn " + id_ + " phải trong [1,20]");
}

void Table::occupy() {
    if (status_ != TableStatus::Free) throw TableOccupiedException(id_);
    status_ = TableStatus::Occupied;
}

void Table::release() {
    if (status_ == TableStatus::Free) throw InvalidOrderException("bàn " + id_ + " đang trống, không thể giải phóng");
    status_ = TableStatus::Free;
}

void Table::markMerged() {
    if (status_ != TableStatus::Occupied) {
        throw InvalidOrderException("chỉ bàn đang dùng mới gộp được (bàn " + id_ + ": " + toString(status_) + ")");
    }
    status_ = TableStatus::Merged;
}

Table& TableManager::add(const Table& table) {
    if (tables_.contains(table.id())) throw InvalidDataException("trùng mã bàn: " + table.id());
    tables_.insert({table.id(), table});
    return tables_.at(table.id());
}

Table& TableManager::get(const std::string& id) {
    if (!tables_.contains(id)) throw NotFoundException("bàn", id);
    return tables_.at(id);
}

const Table& TableManager::get(const std::string& id) const {
    if (!tables_.contains(id)) throw NotFoundException("bàn", id);
    return tables_.at(id);
}

std::vector<const Table*> TableManager::findFreeTables(int minSeats) const {
    std::vector<const Table*> result;
    for (const auto& [id, table] : tables_) {
        if (table.status() == TableStatus::Free && table.seats() >= minSeats) result.push_back(&table);
    }
    std::sort(result.begin(), result.end(), [](const Table* a, const Table* b) {
        if (a->seats() != b->seats()) return a->seats() < b->seats();
        return a->id() < b->id();
    });
    return result;
}
