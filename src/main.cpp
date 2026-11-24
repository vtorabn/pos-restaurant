// Điểm vào chương trình console. Cách dùng: xem README.md hoặc `pos_app --help`.
#include <fstream>
#include <iostream>
#include <string>

#include "Exceptions.h"
#include "PosApp.h"

namespace {

void printUsage() {
    std::cout << "Cách dùng: pos_app [--data-dir DIR] [--out-dir DIR] [--script FILE]\n"
                 "                   [--fixed-time \"YYYY-MM-DD HH:MM:SS\"] [--resume]\n"
                 "  --script FILE   chạy các lệnh trong FILE (chế độ demo, in lại từng lệnh)\n"
                 "  --resume        nạp tồn kho từ OUT/inventory_state.csv nếu có\n";
}

}  // namespace

int main(int argc, char** argv) {
    pos::PosConfig config;
    std::string scriptPath;
    try {
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            const auto needValue = [&]() -> std::string {
                if (i + 1 >= argc) throw pos::InvalidDataException("thiếu giá trị cho " + arg);
                return argv[++i];
            };
            if (arg == "--data-dir")
                config.dataDir = needValue();
            else if (arg == "--out-dir")
                config.outDir = needValue();
            else if (arg == "--script")
                scriptPath = needValue();
            else if (arg == "--fixed-time")
                config.fixedTimestamp = needValue();
            else if (arg == "--resume")
                config.resumeInventory = true;
            else if (arg == "--help" || arg == "-h") {
                printUsage();
                return 0;
            } else
                throw pos::InvalidDataException("tham số lạ: " + arg);
        }

        pos::PosApp app(config, std::cout);
        app.load();
        if (!scriptPath.empty()) {
            std::ifstream script(scriptPath);
            if (!script) throw pos::DataFileException(scriptPath, 0, "không mở được file kịch bản");
            return app.run(script, pos::PosApp::InputMode::Script);
        }
        return app.run(std::cin, pos::PosApp::InputMode::Interactive);
    } catch (const pos::PosException& e) {
        std::cerr << "Lỗi: " << e.what() << '\n';
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Lỗi hệ thống: " << e.what() << '\n';
        return 1;
    }
}
