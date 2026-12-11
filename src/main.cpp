#include <cstdlib>
#include <fstream>
#include <iostream>
#include "Ui.h"

// Cách dùng: pos_app            -> chạy menu tương tác
//            pos_app --demo     -> chạy kịch bản mẫu (make demo)
int main(int argc, char* argv[]) {
#ifdef _WIN32
    std::system("chcp 65001 > nul");  // hiển thị tiếng Việt UTF-8 trên console Windows
#endif
    std::string dir = "data";
    bool demoMode = argc > 1 && std::string(argv[1]) == "--demo";
    std::ifstream probe{dir + "/menu.csv"};
    if (!probe) dir = "../data";  // chạy từ thư mục build
    Restaurant restaurant;
    try {
        restaurant.loadAll(dir);
        Ui ui{restaurant, dir};
        if (demoMode) ui.demo();
        else ui.run();
    } catch (const PosException& e) {
        std::cerr << "Lỗi: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
