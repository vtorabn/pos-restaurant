#include "KitchenLogObserver.h"

#include "Exceptions.h"

KitchenLogObserver::KitchenLogObserver(const std::string& path) : path_(path), out_(path, std::ios::app) {
    if (!out_) throw DataFileException(path, 0, "không mở được file log bếp để ghi (thư mục có tồn tại không?)");
}

void KitchenLogObserver::onTicketSent(const KitchenTicket& ticket) {
    out_ << ticket.toString() << std::endl;  // endl: xuống dòng và ghi ngay xuống file
    if (!out_) throw DataFileException(path_, 0, "ghi log bếp thất bại");
}
