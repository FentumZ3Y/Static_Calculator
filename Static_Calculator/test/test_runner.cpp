#include "test_runner.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <clocale>
#endif

void runCoreTests(TestRunner& runner);
void runMathUnivariateTests(TestRunner& runner);
void runMathMultivariateTests(TestRunner& runner);
void runGenIoTests(TestRunner& runner);

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#else
    std::setlocale(LC_ALL, "");
#endif

    TestRunner runner;

    runCoreTests(runner);
    runMathUnivariateTests(runner);
    runMathMultivariateTests(runner);
    runGenIoTests(runner);

    return runner.printSummary();
}