#pragma once
#include <fstream>
#include <string>

#include "IOrderObserver.h"

namespace pos {

// Observer ghi phiếu bếp vào file log. ofstream là thành viên => RAII (tự đóng khi hủy).
class KitchenLogObserver final : public IOrderObserver {
public:
    explicit KitchenLogObserver(const std::string& path);  // không mở được -> DataFileException
    void onTicketSent(const KitchenTicket& ticket) override;  // ghi lỗi -> DataFileException

private:
    std::string path_;
    std::ofstream out_;
};

}  // namespace pos
