// Unit test cho cây ngoại lệ của hệ thống POS (Exceptions.h).
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "Exceptions.h"

using namespace pos;

// Mọi ngoại lệ con đều bắt được qua lớp cha PosException (ném theo giá trị, bắt theo const&).
void test_all_subclasses_caught_via_base() {
    try { throw InvalidOrderException("x"); } catch (const PosException&) {}
    try { throw TableOccupiedException("T01"); } catch (const PosException&) {}
    try { throw NotFoundException("mon", "F99"); } catch (const PosException&) {}
    try { throw DuplicateEntryException("ma mon", "F01"); } catch (const PosException&) {}
    try { throw OutOfIngredientException("ga", 4, 3); } catch (const PosException&) {}
    try { throw InvalidPromotionException("x"); } catch (const PosException&) {}
    try { throw InvalidDataException("x"); } catch (const PosException&) {}
    try { throw DataFileException("a.csv", 3, "x"); } catch (const PosException&) {}

    std::cout << "  [PASS] Test all subclasses caught via base\n";
}

// PosException kế thừa std::runtime_error nên what() dùng được.
void test_derives_from_runtime_error() {
    try {
        throw InvalidOrderException("abc");
    } catch (const std::runtime_error& e) {
        assert(std::string(e.what()).find("abc") != std::string::npos);
    }
    static_assert(std::is_base_of_v<std::exception, PosException>);
    static_assert(std::is_base_of_v<std::runtime_error, PosException>);

    std::cout << "  [PASS] Test derives from runtime_error\n";
}

void test_out_of_ingredient_carries_details() {
    const OutOfIngredientException e("ga", 4, 3);
    assert(e.ingredient() == "ga");
    assert(e.required() == 4);
    assert(e.available() == 3);
    assert(std::string(e.what()).find("cần 4, còn 3") != std::string::npos);

    std::cout << "  [PASS] Test out of ingredient carries details\n";
}

void test_data_file_exception_reports_path_and_line() {
    const DataFileException withLine("data/menu.csv", 7, "sai giá");
    assert(std::string(withLine.what()) == "data/menu.csv:7: sai giá");
    assert(withLine.path() == "data/menu.csv");
    assert(withLine.line() == 7);

    const DataFileException noLine("data/menu.csv", 0, "không mở được");  // line 0 = không gắn dòng
    assert(std::string(noLine.what()) == "data/menu.csv: không mở được");
    assert(noLine.line() == 0);

    std::cout << "  [PASS] Test data file exception reports path and line\n";
}

// Ngoại lệ chuẩn không liên quan (logic_error) KHÔNG được bắt bởi PosException.
void test_unrelated_std_exceptions_are_not_pos_exceptions() {
    bool caughtAsPos = false;
    bool caughtAsLogic = false;
    try {
        try {
            throw std::logic_error("lap trinh sai");
        } catch (const PosException&) {
            caughtAsPos = true;
        }
    } catch (const std::logic_error&) {
        caughtAsLogic = true;
    }
    assert(!caughtAsPos);
    assert(caughtAsLogic);

    std::cout << "  [PASS] Test unrelated std exceptions are not PosException\n";
}

int main() {
    std::cout << "== test_exceptions\n";
    test_all_subclasses_caught_via_base();
    test_derives_from_runtime_error();
    test_out_of_ingredient_carries_details();
    test_data_file_exception_reports_path_and_line();
    test_unrelated_std_exceptions_are_not_pos_exceptions();
    std::cout << "  => TAT CA TEST EXCEPTIONS DAT\n";
    return 0;
}
