#include "controller/app_controller.h"

#include <exception>
#include <iostream>

int main() {
    try {
        AppController app;
        app.run();
    }
    catch (const std::exception& e) {
        std::cerr << "КРИТИЧЕСКАЯ ОШИБКА " << e.what() << "\n";
    }
    catch (...) {
        std::cerr << "КРИТИЧЕСКАЯ ОШИБКА - Неизвестное исключение.\n";
    }

    return 0;
}