#include "test_utils.hpp"

int main() {
    for (const auto& test : registry()) {
        std::cout << "[RUN ] " << test.name << std::endl;
        try {
            test.body();
        } catch (const std::exception& e) {
            ++failureCount();
            std::cout << "    [FAIL] exception ngoai du kien: " << e.what() << std::endl;
        }
    }
    if (failureCount() == 0) {
        std::cout << "TAT CA TEST DEU XANH" << std::endl;
        return 0;
    }
    std::cout << "CO " << failureCount() << " LOI" << std::endl;
    return 1;
}
