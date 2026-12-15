#include <iomanip>
#include <iostream>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

#include "core/data_sample.h"
#include "core/dataset_manager.h"
#include "core/exceptions.h"
#include "math/stat_engine.h"

namespace {

    void printHeader(const std::string& title) {
        std::cout << "\n============================================================\n"
            << "  " << title << "\n"
            << "============================================================\n";
    }

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::cout << std::fixed << std::setprecision(4);

    try {
        // 1. Создание двух выборок по 40 элементов и загрузка в DatasetManager
        // Sample_X: близка к N(50, 7^2), есть повторы 50.0 (чтобы посчиталась мода)
        std::vector<double> rawX = {
            48.1, 56.2, 42.3, 50.0, 61.2, 45.2, 53.9, 37.5, 50.0, 58.3,
            44.5, 51.8, 39.1, 55.4, 47.4, 63.0, 49.3, 52.5, 41.0, 57.1,
            46.0, 54.6, 34.2, 50.6, 59.6, 43.8, 51.2, 46.8, 65.4, 48.9,
            53.1, 50.0, 48.5, 51.5, 46.4, 53.6, 44.0, 56.0, 41.8, 58.8
        };

        // Sample_Y: линейно связана с X (y ≈ 1.4*x + 15 + шум), все значения уникальны
        std::vector<double> rawY = {
            81.5, 94.8, 73.1, 86.2, 102.4, 77.9, 90.1, 68.4, 84.0, 96.2,
            79.0, 88.5, 70.2, 91.6, 82.8, 101.5, 83.7, 89.4, 71.8, 95.3,
            80.1, 92.7, 63.5, 85.9, 99.0,  75.4, 87.3, 78.6, 107.2, 84.5,
            88.2, 85.1, 81.9, 87.8, 79.4,  91.0, 76.2, 93.5, 74.6, 97.1
        };

        DatasetManager manager;
        manager.addSample(DataSample(rawX, "Sample_X"));
        manager.addSample(DataSample(rawY, "Sample_Y"));

        const DataSample& sampleX = manager.getActiveSample(); // автоматически Sample_X
        const DataSample& sampleY = manager.getSample("Sample_Y");

        StatEngine engine(0.05);

        printHeader("1. ХРАНИЛИЩЕ ВЫБОРОК (DatasetManager)");
        std::cout << "Всего выборок:    " << manager.count() << "\n"
            << "Активная выборка: " << sampleX.GetName()
            << " (N = " << sampleX.Size() << ")\n"
            << "Вторая выборка:   " << sampleY.GetName()
            << " (N = " << sampleY.Size() << ")\n";

        // 2. Описательная статистика (пакетный прогон + проверка изоляции ошибок)
        printHeader("2. ОПИСАТЕЛЬНАЯ СТАТИСТИКА (Sample_X и Sample_Y)");
        std::map<std::string, std::string> errorsX;
        std::map<std::string, std::string> errorsY;
        auto statsX = engine.calculateAllUnivariate(sampleX, &errorsX);
        auto statsY = engine.calculateAllUnivariate(sampleY, &errorsY);

        std::cout << std::left << std::setw(22) << "Метрика"
            << std::right << std::setw(14) << "Sample_X"
            << std::setw(14) << "Sample_Y" << "\n"
            << std::string(50, '-') << "\n";

        for (const std::string& name : engine.getUnivariateNames()) {
            std::cout << std::left << std::setw(22) << name << std::right;
            if (statsX.count(name)) {
                std::cout << std::setw(14) << statsX[name];
            }
            else {
                std::cout << std::setw(14) << "N/A";
            }
            if (statsY.count(name)) {
                std::cout << std::setw(14) << statsY[name];
            }
            else {
                std::cout << std::setw(14) << "N/A";
            }
            std::cout << "\n";
        }

        if (!errorsY.empty()) {
            std::cout << "\nОжидаемые ограничения для Sample_Y:\n";
            for (const auto& [metric, msg] : errorsY) {
                std::cout << "  [" << metric << "] " << msg << "\n";
            }
        }

        // 3. Гистограмма (правило Стёрджеса)
        printHeader("3. ГИСТОГРАММА (Sample_X)");
        HistogramResult hist = engine.buildHistogram(sampleX);
        std::cout << "Интервалов: " << hist.bins.size()
            << " | Ширина шага: " << hist.binWidth << "\n\n";
        for (const auto& bin : hist.bins) {
            std::cout << "[" << std::setw(7) << bin.lowerBound << "; "
                << std::setw(7) << bin.upperBound << "] "
                << "n=" << std::setw(2) << bin.count
                << " (" << std::setw(6) << (bin.relativeFrequency * 100.0) << "%) | "
                << std::string(bin.count * 2, '#') << "\n";
        }

        // 4. Тесты на нормальность (Харке-Бера и Хи-квадрат Пирсона)
        printHeader("4. ТЕСТЫ НА НОРМАЛЬНОСТЬ (Sample_X, alpha = 0.05)");
        std::map<std::string, std::string> normErrors;
        auto normResults = engine.calculateAllNormality(sampleX, &normErrors);
        for (const auto& [key, res] : normResults) {
            std::cout << res.testName << " (" << key << "):\n"
                << "  Статистика = " << res.statistic
                << " | df = " << res.degreesOfFreedom
                << " | p-value = " << res.pValue
                << " | Вывод: " << (res.isNormal ? "Нормальное (H0 принята)"
                    : "Не нормальное (H0 отвергнута)")
                << "\n";
        }
        for (const auto& [key, msg] : normErrors) {
            std::cout << "  [" << key << "] Неприменим: " << msg << "\n";
        }

        // 5. Корреляции (Пирсон, Спирмен, Кендалл)
        printHeader("5. КОРРЕЛЯЦИОННЫЙ АНАЛИЗ (Sample_X vs Sample_Y)");
        std::map<std::string, std::string> corrErrors;
        auto corrResults = engine.calculateAllBivariate(sampleX, sampleY, &corrErrors);
        for (const auto& [name, value] : corrResults) {
            std::cout << std::left << std::setw(18) << name << " = " << value << "\n";
        }

        // 6. Парная линейная регрессия + прогноз
        printHeader("6. ЛИНЕЙНАЯ РЕГРЕССИЯ (Y от X)");
        RegressionResult reg = engine.calculateRegression("Linear", sampleX, sampleY);
        double testX = 55.0;
        std::cout << "Уравнение: " << reg.formula << "\n"
            << "R^2:       " << reg.rSquared << "\n";

        // 7. Однофакторный дисперсионный анализ (через reference_wrapper)
        printHeader("7. ОДНОФАКТОРНЫЙ ДИСПЕРСИОННЫЙ АНАЛИЗ (ANOVA)");
        auto groups = manager.getSamples({ "Sample_X", "Sample_Y" });
        AnovaResult anova = engine.calculateMultivariate("OneWayAnova", groups);
        std::cout << "F-статистика:  " << anova.fStat << "\n"
            << "dfBetween:     " << anova.dfBetween
            << " | dfWithin: " << anova.dfWithin << "\n"
            << "p-value:       " << anova.pValue << "\n"
            << "Различия:      "
            << (anova.isSignificant ? "Статистически значимы (H0 отвергнута)"
                : "Незначимы (H0 принята)")
            << "\n";

        // 8. Быстрая проверка иерархии исключений
        printHeader("8. ПРОВЕРКА ОБРАБОТКИ ИСКЛЮЧЕНИЙ");
        try {
            (void)manager.getSample("Unknown_Sample");
        }
        catch (const DatasetException& e) {
            std::cout << "Поймано DatasetException: " << e.what() << "\n";
        }
        try {
            engine.setSignificanceLevel(1.5);
        }
        catch (const MathDomainException& e) {
            std::cout << "Поймано MathDomainException: " << e.what() << "\n";
        }

    }
    catch (const std::exception& e) {
        std::cerr << "\n[Критическая ошибка] " << e.what() << "\n";
        return 1;
    }

    return 0;
}