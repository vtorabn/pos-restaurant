#pragma once
#include <fstream>
#include <string>

#include "IOrderObserver.h"

// Observer ghi phiếu bếp vào file log. ofstream là thành viên => RAII, tự đóng file khi đối tượng bị hủy (Bài 8).
class KitchenLogObserver final : public IOrderObserver {
public:
    explicit KitchenLogObserver(const std::string& path);      // không mở được -> DataFileException
    void onTicketSent(const KitchenTicket& ticket) override;   // ghi lỗi -> DataFileException

private:
    std::string path_;
    std::ofstream out_;
};
