#include "test_utils.hpp"

#include <stdexcept>

static void throwWithLocalObject(bool& destroyed) {
    class LocalResource {
    public:
        explicit LocalResource(bool& state) : state_(state) {}
        ~LocalResource() { state_ = true; }
    private:
        bool& state_;
    } resource(destroyed);

    throw std::runtime_error("loi trong ham");
}

int main() {
    bool caught = false;
    try {
        throw InvalidDataException("du lieu sai");
    } catch (const PosException& e) {
        caught = std::string(e.what()).find("du lieu sai") != std::string::npos;
    } catch (const std::exception&) {
    }
    check(caught, "ngoai le cu the duoc bat qua lop cha PosException");

    caught = false;
    try {
        throw OutOfIngredientException("bun", 5, 3);
    } catch (const std::exception& e) {
        caught = std::string(e.what()).find("bun") != std::string::npos;
    }
    check(caught, "ngoai le POS ke thua std::exception va co what()");

    caught = false;
    try {
        throw OutOfIngredientException("bun", 5, 3);
    } catch (const OutOfIngredientException& e) {
        caught = e.ingredient() == "bun" && e.required() == 5 && e.available() == 3;
    } catch (const std::exception&) {
    }
    check(caught, "ngoai le co the mang theo du lieu phu");

    const DataFileException fileError("data/menu.csv", 7, "sai gia");
    check(std::string(fileError.what()) == "data/menu.csv:7: sai gia", "what() tra ve noi dung loi kem duong dan va dong");

    bool destroyed = false;
    caught = false;
    try {
        throwWithLocalObject(destroyed);
    } catch (const std::runtime_error& e) {
        caught = std::string(e.what()) == "loi trong ham";
    }
    check(caught, "catch bat ngoai le runtime_error");
    check(destroyed, "stack unwinding goi ham huy cua doi tuong cuc bo");

    bool caughtInner = false;
    bool caughtOuter = false;
    try {
        try {
            throw InvalidOrderException("order sai");
        } catch (const PosException&) {
            caughtInner = true;
            throw;
        }
    } catch (const PosException&) {
        caughtOuter = true;
    }
    check(caughtInner && caughtOuter, "throw; nem lai ngoai le goc len tang goi");

    bool caughtSpecific = false;
    try {
        throw std::out_of_range("ngoai bien");
    } catch (const std::out_of_range&) {
        caughtSpecific = true;
    } catch (const std::exception&) {
    }
    check(caughtSpecific, "catch cu the duoc dat truoc catch tong quat");
    return finishTest("test_exceptions");
}
