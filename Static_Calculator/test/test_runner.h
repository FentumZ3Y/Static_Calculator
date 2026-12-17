#pragma once

#include <cmath>
#include <exception>
#include <functional>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

constexpr double TEST_EPSILON = 1e-9;

class TestFailure : public std::runtime_error {
public:
    explicit TestFailure(const std::string& message)
        : std::runtime_error(message) {}
};

class TestRunner {
public:
    void beginSuite(const std::string& suiteName) {
        std::cout << "\n============================================================\n";
        std::cout << "  " << suiteName << "\n";
        std::cout << "============================================================\n";
    }

    void runTest(const std::string& name, const std::function<void()>& testFunc) {
        ++total_;
        try {
            testFunc();
            ++passed_;
            std::cout << "[OK]   Тест " << total_ << ": " << name << "\n";
        }
        catch (const TestFailure& e) {
            std::cout << "[FAIL] Тест " << total_ << ": " << name << "\n";
            std::cout << "       Причина: " << e.what() << "\n";
        }
        catch (const std::exception& e) {
            std::cout << "[FAIL] Тест " << total_ << ": " << name << "\n";
            std::cout << "       Неожиданное исключение: " << e.what() << "\n";
        }
        catch (...) {
            std::cout << "[FAIL] Тест " << total_ << ": " << name << "\n";
            std::cout << "       Неожиданное неизвестное исключение.\n";
        }
    }

    int printSummary() const {
        std::cout << "\n------------------------------------------------------------\n";
        std::cout << "Итог: пройдено " << passed_ << " из " << total_ << " тестов.\n";
        std::cout << "------------------------------------------------------------\n";
        return (passed_ == total_) ? 0 : 1;
    }

private:
    int passed_ = 0;
    int total_ = 0;
};

inline bool isNear(double actual, double expected, double eps = TEST_EPSILON) {
    if (std::isnan(actual) || std::isnan(expected)) {
        return false;
    }
    return std::abs(actual - expected) <= eps;
}

#define CHECK_TRUE(cond)                                                            \
    do {                                                                            \
        if (!(cond)) {                                                              \
            throw TestFailure(std::string("Ожидалось true для условия: ") + #cond); \
        }                                                                           \
    } while (false)

#define CHECK_FALSE(cond)                                                            \
    do {                                                                             \
        if (cond) {                                                                  \
            throw TestFailure(std::string("Ожидалось false для условия: ") + #cond); \
        }                                                                            \
    } while (false)

#define CHECK_EQ(actual, expected)                                              \
    do {                                                                        \
        auto actualVal_ = (actual);                                             \
        auto expectedVal_ = (expected);                                         \
        if (!(actualVal_ == expectedVal_)) {                                    \
            std::ostringstream oss_;                                            \
            oss_ << std::boolalpha                                              \
                 << "Ожидалось: " << expectedVal_                               \
                 << " | Получено: " << actualVal_;                              \
            throw TestFailure(oss_.str());                                      \
        }                                                                       \
    } while (false)

#define CHECK_NEAR(actual, expected, eps)                                       \
    do {                                                                        \
        double actualVal_ = (actual);                                           \
        double expectedVal_ = (expected);                                       \
        double epsVal_ = (eps);                                                 \
        if (!isNear(actualVal_, expectedVal_, epsVal_)) {                       \
            std::ostringstream oss_;                                            \
            oss_ << std::fixed << std::setprecision(9)                          \
                 << "Ожидалось: " << expectedVal_                               \
                 << " (+- " << epsVal_ << ")"                                   \
                 << " | Получено: " << actualVal_;                              \
            throw TestFailure(oss_.str());                                      \
        }                                                                       \
    } while (false)

#define CHECK_THROWS(expr, ExcType)                                             \
    do {                                                                        \
        bool caughtExpected_ = false;                                           \
        try {                                                                   \
            (void)(expr);                                                       \
        } catch (const ExcType&) {                                              \
            caughtExpected_ = true;                                             \
        } catch (const std::exception& e_) {                                    \
            throw TestFailure(std::string("Ожидалось исключение ") + #ExcType + \
                              ", но поймано другое: " + e_.what());             \
        }                                                                       \
        if (!caughtExpected_) {                                                 \
            throw TestFailure(std::string("Ожидалось исключение ") + #ExcType + \
                              ", но исключение не было выброшено");             \
        }                                                                       \
    } while (false)

#define CHECK_THROWS_ANY(expr)                                                  \
    do {                                                                        \
        bool caughtAny_ = false;                                                \
        try {                                                                   \
            (void)(expr);                                                       \
        } catch (const std::exception&) {                                       \
            caughtAny_ = true;                                                  \
        }                                                                       \
        if (!caughtAny_) {                                                      \
            throw TestFailure("Ожидалось исключение, но оно не было выброшено");\
        }                                                                       \
    } while (false)