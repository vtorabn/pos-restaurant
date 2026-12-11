#pragma once
#include <functional>
#include <string>
#include <vector>
#include "Restaurant.h"

// Giao diện console dạng menu số; mỗi nhóm chức năng có menu con riêng.
class Ui {
    Restaurant& r;
    std::string dir;
    void loop(const std::string& title, const std::vector<std::string>& opts, const std::function<void(int)>& handle);
    std::string pickTable();  // đọc mã bàn (T01...) và kiểm tra bàn tồn tại
    std::string pickPromo();
    void tableMenu();
    void menuMenu();
    void kitchenMenu();
    void paymentMenu();
    void reportMenu();
    void systemMenu();
public:
    void demo();  // kịch bản mẫu chạy không cần nhập (make demo)
    Ui(Restaurant& restaurant, const std::string& dataDir) : r{restaurant}, dir{dataDir} {}
    void run();
};
