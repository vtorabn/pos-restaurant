#include <stdexcept>
#include "ProjectInfo.h"
#include "test_utils.hpp"

TEST_CASE(smoke_test_math) {
    check(1 + 1 == 2, "1 + 1 phai bang 2");
}

TEST_CASE(project_name_is_correct) {
    check(projectName() == "POS Restaurant", "Ten project phai la POS Restaurant");
}
