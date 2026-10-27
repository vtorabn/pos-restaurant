#include <functional>
#include <stdexcept>

#include "Exceptions.h"
#include "test_utils.hpp"

using namespace pos;

namespace {
// Ném theo GIÁ TRỊ; hàm trả về true nếu bắt được qua const PosException& (lớp cha).
bool caughtAsPosException(const std::function<void()>& thrower) {
    try {
        thrower();
    } catch (const PosException&) {
        return true;
    }
    return false;
}
}  // namespace

TEST(all_subclasses_caught_via_base_const_ref) {
    CHECK(caughtAsPosException([] { throw InvalidOrderException("x"); }));
    CHECK(caughtAsPosException([] { throw TableOccupiedException("T01"); }));
    CHECK(caughtAsPosException([] { throw NotFoundException("món", "F99"); }));
    CHECK(caughtAsPosException([] { throw DuplicateEntryException("mã món", "F01"); }));
    CHECK(caughtAsPosException([] { throw OutOfIngredientException("ga", 4, 3); }));
    CHECK(caughtAsPosException([] { throw InvalidPromotionException("x"); }));
    CHECK(caughtAsPosException([] { throw InvalidDataException("x"); }));
    CHECK(caughtAsPosException([] { throw DataFileException("a.csv", 3, "x"); }));
}

TEST(derives_from_std_runtime_error) {
    try {
        throw InvalidOrderException("x");
    } catch (const std::runtime_error& e) {
        CHECK(std::string(e.what()).find("x") != std::string::npos);
    }
    CHECK((std::is_base_of_v<std::exception, PosException>));
}

TEST(out_of_ingredient_carries_details) {
    const OutOfIngredientException e("ga", 4, 3);
    CHECK_EQ(e.ingredient(), std::string("ga"));
    CHECK_EQ(e.required(), 4);
    CHECK_EQ(e.available(), 3);
    CHECK(std::string(e.what()).find("cần 4, còn 3") != std::string::npos);
}

TEST(data_file_exception_reports_path_and_line) {
    const DataFileException withLine("data/menu.csv", 7, "sai giá");
    CHECK_EQ(std::string(withLine.what()), std::string("data/menu.csv:7: sai giá"));
    CHECK_EQ(withLine.line(), std::size_t{7});
    const DataFileException noLine("data/menu.csv", 0, "không mở được");
    CHECK_EQ(std::string(noLine.what()), std::string("data/menu.csv: không mở được"));
}

TEST(unrelated_std_exceptions_are_not_pos_exceptions) {
    CHECK(!caughtAsPosException([] {
        try {
            throw std::logic_error("lập trình sai");
        } catch (const PosException&) {
            throw;
        } catch (const std::logic_error&) {
            // bị bắt ở đây, không phải PosException
        }
    }));
}

TEST_MAIN()
