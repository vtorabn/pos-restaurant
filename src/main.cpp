// Điểm vào chương trình console. Người dùng thao tác trực tiếp qua menu số.
#include <fstream>
#include <iostream>
#include <string>

#include "Exceptions.h"
#include "PosApp.h"

int main(int argc, char* argv[]) {
    try {
        PosConfig config;  // mặc định: đọc data/, ghi output/
        const bool demoMode = argc == 2 && std::string(argv[1]) == "--demo";
        if (demoMode) config.outDir = "output/demo";  // demo có dữ liệu riêng, không đụng hóa đơn thật

        PosApp app(config, std::cout);
        app.load();

        // Chế độ demo tự động được gọi riêng bởi `make demo` hoặc `--demo`.
        if (demoMode) {
            std::ifstream script(config.dataDir + "/demo_script.txt");
            if (!script) {
                throw DataFileException(config.dataDir + "/demo_script.txt", 0,
                                        "không mở được kịch bản demo menu số");
            }
            app.runMenu(script, true);
            return 0;
        }
        if (argc > 1) {
            std::cerr << "Cách dùng: ./build/pos_app [--demo]\n";
            return 2;
        }

        // Khi chạy bình thường, mở thẳng menu chính gồm 6 nhóm chức năng.
        app.runMenu(std::cin);
    } catch (const PosException&) {
        std::cerr << "Không thể khởi động POS. Vui lòng kiểm tra thư mục data/ và output/.\n";
        return 1;
    } catch (const std::exception&) {
        std::cerr << "Đã xảy ra lỗi khi khởi động chương trình. Vui lòng kiểm tra cấu hình.\n";
        return 1;
    }
    return 0;
}
