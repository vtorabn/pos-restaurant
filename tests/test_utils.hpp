#pragma once
#include <exception>
#include <functional>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

struct TestCase {
    std::string name;
    std::function<void()> body;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

inline int& failureCount() {
    static int failures = 0;
    return failures;
}

struct Registrar {
    Registrar(const std::string& name, std::function<void()> body) {
        registry().push_back({name, std::move(body)});
    }
};

#define TEST_CASE(name) \
    static void name(); \
    static Registrar registrar_##name(#name, name); \
    static void name()

inline void check(bool condition, const std::string& message) {
    if (!condition) {
        ++failureCount();
        std::cout << "    [FAIL] " << message << std::endl;
    }
}

template <typename ExceptionType, typename Func>
void expectThrows(Func&& func, const std::string& message) {
    try {
        func();
    } catch (const ExceptionType&) {
        return; 
    } catch (...) {
        ++failureCount();
        std::cout << "    [FAIL] " << message << " (nem sai loai exception)" << std::endl;
        return;
    }
    ++failureCount();
    std::cout << "    [FAIL] " << message << " (khong nem exception nao)" << std::endl;
}
