#include "Table.h"

#include <algorithm>

#include "Exceptions.h"
#include "StringUtil.h"

namespace pos {

std::string toString(TableStatus status) {
    switch (status) {
        case TableStatus::Free: return "Trống";
        case TableStatus::Occupied: return "Đang dùng";
        case TableStatus::Merged: return "Đã gộp";
    }
    return "?";
}

Table::Table(std::string id, int seats) : id_(std::move(id)), seats_(seats) {
    if (util::trim(id_).empty()) throw InvalidDataException("mã bàn rỗng");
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

Table& TableManager::add(Table table) {
    const std::string id = table.id();
    const auto [it, inserted] = tables_.emplace(id, std::move(table));
    if (!inserted) throw DuplicateEntryException("mã bàn", id);
    return it->second;
}

Table& TableManager::get(const std::string& id) {
    const auto it = tables_.find(id);
    if (it == tables_.end()) throw NotFoundException("bàn", id);
    return it->second;
}

const Table& TableManager::get(const std::string& id) const {
    const auto it = tables_.find(id);
    if (it == tables_.end()) throw NotFoundException("bàn", id);
    return it->second;
}

std::vector<const Table*> TableManager::findFreeTables(int minSeats) const {
    std::vector<const Table*> all;
    all.reserve(tables_.size());
    for (const auto& [id, table] : tables_) all.push_back(&table);
    std::vector<const Table*> result;
    std::copy_if(all.begin(), all.end(), std::back_inserter(result), [minSeats](const Table* t) {
        return t->status() == TableStatus::Free && t->seats() >= minSeats;
    });
    std::sort(result.begin(), result.end(), [](const Table* a, const Table* b) {
        if (a->seats() != b->seats()) return a->seats() < b->seats();
        return a->id() < b->id();
    });
    return result;
}

}  // namespace pos
