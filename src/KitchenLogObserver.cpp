#include "KitchenLogObserver.h"

#include "Exceptions.h"

namespace pos {

KitchenLogObserver::KitchenLogObserver(const std::string& path) : path_(path), out_(path, std::ios::app) {
    if (!out_) throw DataFileException(path, 0, "không mở được file log bếp để ghi");
}

void KitchenLogObserver::onTicketSent(const KitchenTicket& ticket) {
    out_ << ticket.toString() << '\n';
    out_.flush();
    if (!out_) throw DataFileException(path_, 0, "ghi log bếp thất bại");
}

}  // namespace pos
