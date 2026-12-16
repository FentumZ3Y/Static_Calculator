#include "console_ui.h"

#include <algorithm>
#include <cctype>
#include <clocale>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <set>
#include <sstream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

void ConsoleUI::initConsole() const {
#ifdef _WIN32
    if (isUtf8Charset()) {
        SetConsoleCP(CP_UTF8);
        SetConsoleOutputCP(CP_UTF8);
    }
    else {
        SetConsoleCP(1251);
        SetConsoleOutputCP(1251);
        std::setlocale(LC_ALL, "Russian");
    }
#else
    std::setlocale(LC_ALL, "");
#endif
}

void ConsoleUI::clearScreen() const {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (hOut != INVALID_HANDLE_VALUE && GetConsoleScreenBufferInfo(hOut, &csbi)) {
        DWORD cellCount = static_cast<DWORD>(csbi.dwSize.X) *
            static_cast<DWORD>(csbi.dwSize.Y);
        DWORD written = 0;
        COORD home = { 0, 0 };
        FillConsoleOutputCharacterA(hOut, ' ', cellCount, home, &written);
        FillConsoleOutputAttribute(hOut, csbi.wAttributes, cellCount, home, &written);
        SetConsoleCursorPosition(hOut, home);
        return;
    }
#endif
    std::cout << "\033[2J\033[H" << std::flush;
}

void ConsoleUI::pause() const {
    std::cout << "\nНажмите Enter для продолжения...";
    std::string dummy;
    if (!std::getline(std::cin, dummy)) {
        std::cin.clear();
    }
}

void ConsoleUI::showHeader(const std::string& title) const {
    printSeparator('=', '+');
    int innerWidth = kLineWidth - 4;
    std::string fitted = fitText(title, innerWidth);
    int visLen = visibleLength(fitted);
    int leftPad = std::max(0, (innerWidth - visLen) / 2);
    int rightPad = std::max(0, innerWidth - visLen - leftPad);
    std::cout << "| " << std::string(leftPad, ' ') << fitted
        << std::string(rightPad, ' ') << " |\n";
    printSeparator('=', '+');
}

void ConsoleUI::showMainMenu(const AppStatus& status) const {
    showHeader("СТАТИСТИЧЕСКИЙ КАЛЬКУЛЯТОР");

    std::string activeInfo = status.activeSampleName.empty()
        ? "не выбрана"
        : (status.activeSampleName + " (N = " +
            std::to_string(status.activeSampleSize) + ")");

    printBoxLine("Активная выборка: " + activeInfo);
    printBoxLine("Выборок в памяти: " + std::to_string(status.totalSamples) +
        "   |   Уровень значимости: alpha = " + formatDouble(status.alpha, 4));
    printSeparator('-', '+');

    printBoxLine("ДАННЫЕ И ФАЙЛЫ:");
    printBoxLine("  [1] Управление выборками (просмотр, ввод, правка, удаление)");
    printBoxLine("  [2] Генерация случайной выборки (равномерное / нормальное)");
    printBoxLine("  [3] Работа с файлами (CSV / TXT и экспорт отчёта)");
    printBoxLine("");
    printBoxLine("СТАТИСТИЧЕСКИЙ АНАЛИЗ:");
    printBoxLine("  [4] Описательная статистика активной выборки");
    printBoxLine("  [5] Гистограмма и интервальный ряд (правило Стёрджеса)");
    printBoxLine("  [6] Проверка на нормальность (Харке - Бера и хи-квадрат)");
    printBoxLine("  [7] Двухвыборочный анализ (корреляции и линейная регрессия)");
    printBoxLine("  [8] Однофакторный дисперсионный анализ (One-Way ANOVA)");
    printBoxLine("");
    printBoxLine("НАСТРОЙКИ И ВЫХОД:");
    printBoxLine("  [9] Изменить уровень значимости (alpha)");
    printBoxLine("  [0] Выход");
    printSeparator('-', '+');
}

void ConsoleUI::showSubMenu(const std::string& title,
    const std::vector<std::string>& items) const {
    showHeader(title);
    for (std::size_t i = 0; i < items.size(); ++i) {
        printBoxLine("  [" + std::to_string(i + 1) + "] " + items[i]);
    }
    printBoxLine("  [0] Назад");
    printSeparator('-', '+');
}

void ConsoleUI::showInfo(const std::string& message) const {
    std::cout << "\n[ИНФО] " << message << "\n";
}

void ConsoleUI::showSuccess(const std::string& message) const {
    std::cout << "\n[OK] " << message << "\n";
}

void ConsoleUI::showWarning(const std::string& message) const {
    std::cout << "\n[ПРЕДУПРЕЖДЕНИЕ] " << message << "\n";
}

void ConsoleUI::showError(const std::string& message) const {
    std::cout << "\n[ОШИБКА] " << message << "\n";
}

int ConsoleUI::readMenuChoice(int minChoice, int maxChoice) const {
    return readInt("Выберите пункт [" + std::to_string(minChoice) + ".." +
        std::to_string(maxChoice) + "]: ",
        minChoice, maxChoice);
}

int ConsoleUI::readInt(const std::string& prompt, int minVal, int maxVal) const {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            return minVal;
        }

        std::string cleaned = trim(line);
        int value = 0;
        if (!parseIntToken(cleaned, value)) {
            std::cout << "[!] Ошибка ввода: введите целое число.\n";
            continue;
        }

        if (value < minVal || value > maxVal) {
            std::cout << "[!] Значение должно быть в диапазоне [" << minVal
                << ".." << maxVal << "].\n";
            continue;
        }

        return value;
    }
}

double ConsoleUI::readDouble(const std::string& prompt) const {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            return 0.0;
        }

        std::string cleaned = trim(line);
        double value = 0.0;
        if (!parseDoubleToken(cleaned, value)) {
            std::cout << "[!] Ошибка ввода: введите конечное вещественное число "
                "(например, 3.14 или -0.05).\n";
            continue;
        }

        return value;
    }
}

std::string ConsoleUI::readString(const std::string& prompt, bool allowEmpty) const {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            return "";
        }

        std::string cleaned = trim(line);
        if (!allowEmpty && cleaned.empty()) {
            std::cout << "[!] Поле не может быть пустым. Повторите ввод.\n";
            continue;
        }

        return cleaned;
    }
}

bool ConsoleUI::readYesNo(const std::string& prompt) const {
    while (true) {
        std::cout << prompt << " (y/n): ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            return false;
        }

        std::string cleaned = trim(line);
        if (cleaned == "y" || cleaned == "Y" || cleaned == "yes" || cleaned == "YES" ||
            cleaned == "д" || cleaned == "Д" || cleaned == "да" || cleaned == "ДА") {
            return true;
        }
        if (cleaned == "n" || cleaned == "N" || cleaned == "no" || cleaned == "NO" ||
            cleaned == "н" || cleaned == "Н" || cleaned == "нет" || cleaned == "НЕТ") {
            return false;
        }

        std::cout << "[!] Введите 'y' (да) или 'n' (нет).\n";
    }
}

std::vector<double> ConsoleUI::readDoubleVector(const std::string& prompt) const {
    std::cout << "\n" << prompt << "\n";
    std::cout << "Вводите числа через пробел (можно в несколько строк).\n";
    std::cout << "Для завершения ввода нажмите Enter на пустой строке "
        "(пустая первая строка - отмена).\n";

    std::vector<double> result;
    int lineIndex = 1;

    while (true) {
        std::cout << "Строка " << lineIndex << " > ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            break;
        }

        std::string cleaned = trim(line);
        if (cleaned.empty()) {
            break;
        }

        std::istringstream iss(cleaned);
        std::vector<double> lineValues;
        std::string token;
        bool lineOk = true;
        std::string badToken;

        while (iss >> token) {
            double val = 0.0;
            if (!parseDoubleToken(token, val)) {
                lineOk = false;
                badToken = token;
                break;
            }
            lineValues.push_back(val);
        }

        if (!lineOk) {
            std::cout << "[!] Некорректное число \"" << badToken
                << "\". Вся строка отклонена, повторите её ввод.\n";
            continue;
        }

        if (static_cast<int>(result.size() + lineValues.size()) > kMaxManualSampleSize) {
            std::cout << "[!] Превышен максимальный размер выборки ("
                << kMaxManualSampleSize << "). Строка отклонена.\n";
            continue;
        }

        result.insert(result.end(), lineValues.begin(), lineValues.end());
        ++lineIndex;
    }

    return result;
}

int ConsoleUI::selectSample(const std::vector<SampleSummary>& samples,
    const std::string& prompt) const {
    if (samples.empty()) {
        showWarning("В памяти нет ни одной выборки.");
        return -1;
    }

    displaySampleList(samples);
    std::cout << "  [0] Отмена\n";
    int choice = readInt(prompt + " [0.." + std::to_string(samples.size()) + "]: ",
        0, static_cast<int>(samples.size()));
    return choice - 1; // -1 при отмене
}

std::vector<int> ConsoleUI::selectMultipleSamples(const std::vector<SampleSummary>& samples,
    int minCount,
    const std::string& prompt) const {
    if (static_cast<int>(samples.size()) < minCount) {
        showWarning("Недостаточно выборок в памяти: требуется минимум " +
            std::to_string(minCount) + ".");
        return {};
    }

    displaySampleList(samples);
    std::cout << "Введите номера выборок через пробел (минимум " << minCount
        << "; введите 0 для отмены).\n";

    while (true) {
        std::cout << prompt << " > ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            return {};
        }

        std::string cleaned = trim(line);
        if (cleaned == "0" || cleaned.empty()) {
            return {};
        }

        std::istringstream iss(cleaned);
        std::string token;
        std::vector<int> indices;
        std::set<int> used;
        bool ok = true;

        while (iss >> token) {
            int num = 0;
            if (!parseIntToken(token, num)) {
                std::cout << "[!] \"" << token << "\" не является целым числом.\n";
                ok = false;
                break;
            }
            if (num < 1 || num > static_cast<int>(samples.size())) {
                std::cout << "[!] Номер " << num << " вне диапазона [1.."
                    << samples.size() << "].\n";
                ok = false;
                break;
            }
            if (used.find(num - 1) != used.end()) {
                std::cout << "[!] Выборка #" << num << " указана повторно.\n";
                ok = false;
                break;
            }
            used.insert(num - 1);
            indices.push_back(num - 1);
        }

        if (!ok) {
            continue;
        }

        if (static_cast<int>(indices.size()) < minCount) {
            std::cout << "[!] Выберите не менее " << minCount << " различных выборок.\n";
            continue;
        }

        return indices;
    }
}

void ConsoleUI::displaySampleList(const std::vector<SampleSummary>& samples) const {
    if (samples.empty()) {
        showInfo("Список выборок пуст.");
        return;
    }

    const std::string border =
        "+------+------------------------------------------+------------+-------------+";
    std::cout << "\n" << border << "\n";
    std::cout << "| " << padRight("#", 4)
        << " | " << padRight("Имя выборки", 40)
        << " | " << padLeft("Размер", 10)
        << " | " << padRight("Статус", 11) << " |\n";
    std::cout << border << "\n";

    for (std::size_t i = 0; i < samples.size(); ++i) {
        std::string status = samples[i].isActive ? "[Активна]" : "-";
        std::cout << "| " << padLeft(std::to_string(i + 1), 4)
            << " | " << padRight(fitText(samples[i].name, 40), 40)
            << " | " << padLeft(std::to_string(samples[i].size), 10)
            << " | " << padRight(status, 11) << " |\n";
    }
    std::cout << border << "\n";
}

void ConsoleUI::displaySampleValues(const std::string& sampleName,
    const std::vector<double>& values,
    int pageSize) const {
    if (pageSize <= 0) {
        pageSize = 20;
    }

    int total = static_cast<int>(values.size());
    if (total == 0) {
        showInfo("Выборка \"" + sampleName + "\" пуста.");
        return;
    }

    int totalPages = (total + pageSize - 1) / pageSize;
    int currentPage = 0;

    while (true) {
        clearScreen();
        showHeader("ЭЛЕМЕНТЫ ВЫБОРКИ: " + sampleName);

        int startIdx = currentPage * pageSize;
        int endIdx = std::min(total, startIdx + pageSize);

        printBoxLine("Всего элементов: " + std::to_string(total) +
            "   |   Страница " + std::to_string(currentPage + 1) +
            " из " + std::to_string(totalPages) +
            " (показаны #" + std::to_string(startIdx + 1) +
            ".." + std::to_string(endIdx) + ")");

        const std::string border =
            "+-------------------------------------+--------------------------------------+";
        std::cout << border << "\n";

        int countOnPage = endIdx - startIdx;
        int rows = (countOnPage + 1) / 2;

        for (int r = 0; r < rows; ++r) {
            int leftIdx = startIdx + r;
            int rightIdx = startIdx + r + rows;

            std::string leftCell = "[" + std::to_string(leftIdx + 1) + "] " +
                formatDouble(values[leftIdx], 6);
            std::string rightCell;
            if (rightIdx < endIdx) {
                rightCell = "[" + std::to_string(rightIdx + 1) + "] " +
                    formatDouble(values[rightIdx], 6);
            }

            std::cout << "| " << padRight(fitText(leftCell, 35), 35)
                << " | " << padRight(fitText(rightCell, 36), 36) << " |\n";
        }
        std::cout << border << "\n";

        if (totalPages == 1) {
            break;
        }

        std::cout << "\nНавигация: [Enter / n] след. | [p] пред. | [номер] к странице | [q] выход > ";
        std::string cmd;
        if (!std::getline(std::cin, cmd)) {
            std::cin.clear();
            break;
        }
        cmd = trim(cmd);

        if (cmd == "q" || cmd == "Q" || cmd == "0") {
            break;
        }
        else if (cmd.empty() || cmd == "n" || cmd == "N") {
            if (currentPage + 1 < totalPages) {
                ++currentPage;
            }
        }
        else if (cmd == "p" || cmd == "P") {
            if (currentPage > 0) {
                --currentPage;
            }
        }
        else {
            int targetPage = 0;
            if (parseIntToken(cmd, targetPage) && targetPage >= 1 && targetPage <= totalPages) {
                currentPage = targetPage - 1;
            }
        }
    }
}

void ConsoleUI::displayUnivariateStats(const std::string& sampleName,
    int sampleSize,
    const std::map<std::string, double>& results,
    const std::map<std::string, std::string>& errors) const {
    showHeader("ОПИСАТЕЛЬНАЯ СТАТИСТИКА");
    printBoxLine("Выборка: " + sampleName + "   |   Объём: N = " + std::to_string(sampleSize));

    const std::string border =
        "+----------------------------------------+-----------------------------------+";
    std::cout << border << "\n";
    std::cout << "| " << padRight("Показатель", 38)
        << " | " << padLeft("Значение", 33) << " |\n";
    std::cout << border << "\n";

    static const std::vector<std::string> orderedKeys = {
        "Min", "Max", "Range",
        "Mean", "Median", "Mode",
        "Q1", "Q2", "Q3", "IQR",
        "SampleVariance", "PopulationVariance",
        "SampleStdDev", "PopulationStdDev",
        "Skewness", "Kurtosis"
    };

    std::set<std::string> printed;

    auto printRow = [&](const std::string& key) {
        auto itVal = results.find(key);
        auto itErr = errors.find(key);
        if (itVal == results.end() && itErr == errors.end()) {
            return;
        }

        std::string label = getUnivariateLabel(key);
        std::string valueText = (itVal != results.end())
            ? formatDouble(itVal->second, 4)
            : "Не определено";

        std::cout << "| " << padRight(fitText(label, 38), 38)
            << " | " << padLeft(fitText(valueText, 33), 33) << " |\n";
        printed.insert(key);
        };

    for (const std::string& key : orderedKeys) {
        printRow(key);
    }
    // Вывод любых дополнительных стратегий, зарегистрированных динамически (OCP)
    for (const auto& entry : results) {
        if (printed.find(entry.first) == printed.end()) {
            printRow(entry.first);
        }
    }
    for (const auto& entry : errors) {
        if (printed.find(entry.first) == printed.end()) {
            printRow(entry.first);
        }
    }

    std::cout << border << "\n";
    printErrorNotes(errors, &ConsoleUI::getUnivariateLabel);
}

void ConsoleUI::displayHistogram(const std::string& sampleName,
    const HistogramResult& histogram) const {
    showHeader("ГИСТОГРАММА И ИНТЕРВАЛЬНЫЙ РЯД");
    printBoxLine("Выборка: " + sampleName +
        "   |   N = " + std::to_string(histogram.totalCount) +
        "   |   Интервалов: " + std::to_string(histogram.bins.size()) +
        "   |   Шаг h = " + formatDouble(histogram.binWidth, 4));

    const std::string border =
        "+-------------------------+---------+--------+-------------------------------+";
    std::cout << border << "\n";
    std::cout << "| " << padRight("Интервал", 23)
        << " | " << padLeft("Частота", 7)
        << " | " << padLeft("Доля,%", 6)
        << " | " << padRight("Гистограмма", 29) << " |\n";
    std::cout << border << "\n";

    int maxCount = 0;
    for (const HistogramBin& bin : histogram.bins) {
        if (bin.count > maxCount) {
            maxCount = bin.count;
        }
    }

    constexpr int kMaxBarWidth = 29;

    for (std::size_t i = 0; i < histogram.bins.size(); ++i) {
        const HistogramBin& bin = histogram.bins[i];
        char rightBracket = (i + 1 == histogram.bins.size()) ? ']' : ')';
        std::string interval = "[" + formatDouble(bin.lowerBound, 3) + "; " +
            formatDouble(bin.upperBound, 3) + rightBracket;

        std::string pct = formatDouble(bin.relativeFrequency * 100.0, 1) + "%";

        int barLen = 0;
        if (maxCount > 0 && bin.count > 0) {
            barLen = static_cast<int>(std::round(
                static_cast<double>(bin.count) / maxCount * kMaxBarWidth));
            if (barLen == 0) {
                barLen = 1;
            }
        }
        std::string bar(barLen, '#');

        std::cout << "| " << padRight(fitText(interval, 23), 23)
            << " | " << padLeft(std::to_string(bin.count), 7)
            << " | " << padLeft(pct, 6)
            << " | " << padRight(bar, kMaxBarWidth) << " |\n";
    }

    std::cout << border << "\n";
}

void ConsoleUI::displayNormalityTests(
    const std::string& sampleName,
    int sampleSize,
    const std::map<std::string, NormalityTestResult>& results,
    const std::map<std::string, std::string>& errors) const {
    showHeader("ПРОВЕРКА ГИПОТЕЗЫ О НОРМАЛЬНОСТИ РАСПРЕДЕЛЕНИЯ");
    printBoxLine("Выборка: " + sampleName + "   |   Объём: N = " + std::to_string(sampleSize));

    double shownAlpha = 0.05;
    if (!results.empty()) {
        shownAlpha = results.begin()->second.alpha;
        printBoxLine("Уровень значимости: alpha = " + formatDouble(shownAlpha, 4) +
            "   (H0 не отвергается при p-value >= alpha)");
    }

    const std::string border =
        "+----------------------+------------+------+------------+--------------------+";
    std::cout << border << "\n";
    std::cout << "| " << padRight("Критерий", 20)
        << " | " << padLeft("Статистика", 10)
        << " | " << padLeft("df", 4)
        << " | " << padLeft("p-value", 10)
        << " | " << padRight("Вердикт", 18) << " |\n";
    std::cout << border << "\n";

    static const std::vector<std::string> orderedKeys = {
        "JarqueBera", "PearsonChiSquare"
    };

    std::set<std::string> printed;

    auto printRow = [&](const std::string& key) {
        auto itRes = results.find(key);
        auto itErr = errors.find(key);
        if (itRes == results.end() && itErr == errors.end()) {
            return;
        }

        std::string label = getNormalityLabel(key);
        if (itRes != results.end()) {
            const NormalityTestResult& r = itRes->second;
            std::string verdict = r.isNormal ? "Нормальное (H0)" : "Не норм. (отв. H0)";
            std::cout << "| " << padRight(fitText(label, 20), 20)
                << " | " << padLeft(formatDouble(r.statistic, 4), 10)
                << " | " << padLeft(std::to_string(r.degreesOfFreedom), 4)
                << " | " << padLeft(formatPValue(r.pValue), 10)
                << " | " << padRight(fitText(verdict, 18), 18) << " |\n";
        }
        else {
            std::cout << "| " << padRight(fitText(label, 20), 20)
                << " | " << padLeft("-", 10)
                << " | " << padLeft("-", 4)
                << " | " << padLeft("-", 10)
                << " | " << padRight("Неприменим", 18) << " |\n";
        }
        printed.insert(key);
        };

    for (const std::string& key : orderedKeys) {
        printRow(key);
    }
    for (const auto& entry : results) {
        if (printed.find(entry.first) == printed.end()) {
            printRow(entry.first);
        }
    }
    for (const auto& entry : errors) {
        if (printed.find(entry.first) == printed.end()) {
            printRow(entry.first);
        }
    }

    std::cout << border << "\n";
    printErrorNotes(errors, &ConsoleUI::getNormalityLabel);
}

void ConsoleUI::displayBivariateStats(const std::string& nameX,
    const std::string& nameY,
    int sampleSize,
    const std::map<std::string, double>& results,
    const std::map<std::string, std::string>& errors) const {
    showHeader("КОРРЕЛЯЦИОННЫЙ АНАЛИЗ");
    printBoxLine("X: " + nameX + "   |   Y: " + nameY +
        "   |   Пар: N = " + std::to_string(sampleSize));

    const std::string border =
        "+----------------------------------------+-----------------------------------+";
    std::cout << border << "\n";
    std::cout << "| " << padRight("Коэффициент корреляции", 38)
        << " | " << padLeft("Значение", 33) << " |\n";
    std::cout << border << "\n";

    static const std::vector<std::string> orderedKeys = {
        "Pearson", "Spearman", "Kendall"
    };

    std::set<std::string> printed;

    auto printRow = [&](const std::string& key) {
        auto itVal = results.find(key);
        auto itErr = errors.find(key);
        if (itVal == results.end() && itErr == errors.end()) {
            return;
        }

        std::string label = getBivariateLabel(key);
        std::string valueText = (itVal != results.end())
            ? formatDouble(itVal->second, 4)
            : "Не определено";

        std::cout << "| " << padRight(fitText(label, 38), 38)
            << " | " << padLeft(fitText(valueText, 33), 33) << " |\n";
        printed.insert(key);
        };

    for (const std::string& key : orderedKeys) {
        printRow(key);
    }
    for (const auto& entry : results) {
        if (printed.find(entry.first) == printed.end()) {
            printRow(entry.first);
        }
    }
    for (const auto& entry : errors) {
        if (printed.find(entry.first) == printed.end()) {
            printRow(entry.first);
        }
    }

    std::cout << border << "\n";
    printErrorNotes(errors, &ConsoleUI::getBivariateLabel);
}

void ConsoleUI::displayRegression(const std::string& nameX,
    const std::string& nameY,
    const RegressionResult& regression) const {
    std::cout << "\n";
    printSeparator('-', '+');
    printBoxLine("ЛИНЕЙНАЯ РЕГРЕССИЯ (Y от X): " + nameY + " ~ " + nameX);
    printSeparator('-', '+');
    printBoxLine("Уравнение модели:               " + regression.formula);
    if (regression.coefficients.size() >= 2) {
        printBoxLine("Угловой коэффициент (наклон a): " +
            formatDouble(regression.coefficients[1], 4));
        printBoxLine("Свободный член (сдвиг b):       " +
            formatDouble(regression.coefficients[0], 4));
    }
    printBoxLine("Коэффициент детерминации (R^2): " +
        formatDouble(regression.rSquared, 4));
    printSeparator('-', '+');
}

void ConsoleUI::displayAnova(const std::vector<std::string>& groupNames,
    const AnovaResult& anova,
    double alpha) const {
    showHeader("ОДНОФАКТОРНЫЙ ДИСПЕРСИОННЫЙ АНАЛИЗ (ONE-WAY ANOVA)");

    std::string groupsLine = "Группы (k = " + std::to_string(groupNames.size()) + "): ";
    for (std::size_t i = 0; i < groupNames.size(); ++i) {
        if (i > 0) {
            groupsLine += ", ";
        }
        groupsLine += groupNames[i];
    }

    for (const std::string& wrapped : wrapText(groupsLine, kLineWidth - 4)) {
        printBoxLine(wrapped);
    }

    printSeparator('-', '+');
    printBoxLine("F-статистика Фишера:      " + formatDouble(anova.fStat, 4));
    printBoxLine("Степени свободы (между):  df_between = " +
        std::to_string(anova.dfBetween));
    printBoxLine("Степени свободы (внутри): df_within  = " +
        std::to_string(anova.dfWithin));
    printBoxLine("p-value:                  " + formatPValue(anova.pValue));
    printBoxLine("Уровень значимости:       alpha = " + formatDouble(alpha, 4));
    printSeparator('-', '+');

    std::string verdict = anova.isSignificant
        ? "Вывод: различия между средними статистически ЗНАЧИМЫ (H0 отвергается)."
        : "Вывод: статистически значимых различий не выявлено (H0 не отвергается).";
    for (const std::string& wrapped : wrapText(verdict, kLineWidth - 4)) {
        printBoxLine(wrapped);
    }
    printSeparator('-', '+');
}

bool ConsoleUI::isUtf8Charset() {
    static const bool utf8 = (std::string("А").size() == 2);
    return utf8;
}

std::vector<std::string> ConsoleUI::splitIntoChars(const std::string& text) {
    std::vector<std::string> chars;
    chars.reserve(text.size());

    if (!isUtf8Charset()) {
        for (char ch : text) {
            chars.emplace_back(1, ch);
        }
        return chars;
    }

    std::size_t i = 0;
    while (i < text.size()) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        std::size_t len = 1;
        if ((c & 0x80) == 0x00) {
            len = 1;
        }
        else if ((c & 0xE0) == 0xC0) {
            len = 2;
        }
        else if ((c & 0xF0) == 0xE0) {
            len = 3;
        }
        else if ((c & 0xF8) == 0xF0) {
            len = 4;
        }
        if (i + len > text.size()) {
            len = text.size() - i;
        }
        chars.push_back(text.substr(i, len));
        i += len;
    }
    return chars;
}

int ConsoleUI::visibleLength(const std::string& text) {
    if (!isUtf8Charset()) {
        return static_cast<int>(text.size());
    }

    int count = 0;
    for (unsigned char c : text) {
        if ((c & 0xC0) != 0x80) {
            ++count;
        }
    }
    return count;
}

std::string ConsoleUI::trim(const std::string& text) {
    auto first = std::find_if_not(text.begin(), text.end(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
        });
    if (first == text.end()) {
        return "";
    }
    auto last = std::find_if_not(text.rbegin(), text.rend(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
        }).base();
    return std::string(first, last);
}

std::string ConsoleUI::padRight(const std::string& text, int width) {
    int len = visibleLength(text);
    if (len >= width) {
        return text;
    }
    return text + std::string(width - len, ' ');
}

std::string ConsoleUI::padLeft(const std::string& text, int width) {
    int len = visibleLength(text);
    if (len >= width) {
        return text;
    }
    return std::string(width - len, ' ') + text;
}

std::string ConsoleUI::fitText(const std::string& text, int maxWidth) {
    if (maxWidth <= 0) {
        return "";
    }
    if (visibleLength(text) <= maxWidth) {
        return text;
    }

    std::vector<std::string> chars = splitIntoChars(text);
    std::string result;
    if (maxWidth <= 3) {
        for (int i = 0; i < maxWidth && i < static_cast<int>(chars.size()); ++i) {
            result += chars[i];
        }
        return result;
    }

    int keep = maxWidth - 3;
    for (int i = 0; i < keep && i < static_cast<int>(chars.size()); ++i) {
        result += chars[i];
    }
    result += "...";
    return result;
}

std::vector<std::string> ConsoleUI::wrapText(const std::string& text, int maxWidth) {
    std::vector<std::string> lines;
    if (maxWidth <= 0) {
        return lines;
    }

    std::istringstream iss(text);
    std::string word;
    std::string currentLine;

    while (iss >> word) {
        int wordLen = visibleLength(word);
        if (wordLen > maxWidth) {
            if (!currentLine.empty()) {
                lines.push_back(currentLine);
                currentLine.clear();
            }
            std::vector<std::string> chars = splitIntoChars(word);
            std::string chunk;
            int chunkLen = 0;
            for (const std::string& ch : chars) {
                if (chunkLen == maxWidth) {
                    lines.push_back(chunk);
                    chunk.clear();
                    chunkLen = 0;
                }
                chunk += ch;
                ++chunkLen;
            }
            if (!chunk.empty()) {
                currentLine = chunk;
            }
            continue;
        }

        if (currentLine.empty()) {
            currentLine = word;
        }
        else if (visibleLength(currentLine) + 1 + wordLen <= maxWidth) {
            currentLine += " " + word;
        }
        else {
            lines.push_back(currentLine);
            currentLine = word;
        }
    }

    if (!currentLine.empty()) {
        lines.push_back(currentLine);
    }
    if (lines.empty()) {
        lines.push_back("");
    }
    return lines;
}

std::string ConsoleUI::formatDouble(double value, int precision) {
    if (std::isnan(value)) {
        return "NaN";
    }
    if (std::isinf(value)) {
        return (value > 0.0) ? "+inf" : "-inf";
    }

    double zeroThreshold = std::pow(10.0, -(precision + 1));
    if (std::abs(value) < zeroThreshold) {
        value = 0.0;
    }

    std::ostringstream oss;
    oss.imbue(std::locale::classic());
    oss << std::fixed << std::setprecision(precision) << value;
    return oss.str();
}

std::string ConsoleUI::formatPValue(double pValue) {
    if (std::isnan(pValue)) {
        return "NaN";
    }
    if (pValue > 0.0 && pValue < 0.0001) {
        std::ostringstream oss;
        oss.imbue(std::locale::classic());
        oss << std::scientific << std::setprecision(2) << pValue;
        return oss.str();
    }
    return formatDouble(pValue, 4);
}

bool ConsoleUI::parseIntToken(const std::string& token, int& outValue) {
    if (token.empty()) {
        return false;
    }

    std::istringstream iss(token);
    iss.imbue(std::locale::classic());

    long long value = 0;
    if (!(iss >> value)) {
        return false;
    }

    char extra = '\0';
    if (iss >> extra) {
        return false;
    }

    if (value < std::numeric_limits<int>::min() ||
        value > std::numeric_limits<int>::max()) {
        return false;
    }

    outValue = static_cast<int>(value);
    return true;
}

bool ConsoleUI::parseDoubleToken(const std::string& token, double& outValue) {
    if (token.empty()) {
        return false;
    }

    std::string normalized = token;
    std::replace(normalized.begin(), normalized.end(), ',', '.');

    std::string lower = normalized;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
        });
    if (lower == "nan" || lower == "+nan" || lower == "-nan" ||
        lower == "inf" || lower == "+inf" || lower == "-inf" ||
        lower == "infinity" || lower == "+infinity" || lower == "-infinity") {
        return false;
    }

    std::istringstream iss(normalized);
    iss.imbue(std::locale::classic());

    double value = 0.0;
    if (!(iss >> value)) {
        return false;
    }

    char extra = '\0';
    if (iss >> extra) {
        return false;
    }

    if (!std::isfinite(value)) {
        return false;
    }

    outValue = value;
    return true;
}

std::string ConsoleUI::getUnivariateLabel(const std::string& key) {
    static const std::map<std::string, std::string> labels = {
        { "Min", "Минимум (min)" },
        { "Max", "Максимум (max)" },
        { "Range", "Размах (R)" },
        { "Mean", "Среднее арифметическое" },
        { "Median", "Медиана (Me)" },
        { "Mode", "Мода (Mo)" },
        { "Q1", "Первый квартиль (Q1)" },
        { "Q2", "Второй квартиль (Q2)" },
        { "Q3", "Третий квартиль (Q3)" },
        { "IQR", "Межквартильный размах (IQR)" },
        { "SampleVariance", "Исправленная дисперсия (s^2)" },
        { "PopulationVariance", "Выборочная дисперсия (D)" },
        { "SampleStdDev", "Стандартное отклонение (испр., s)" },
        { "PopulationStdDev", "Стандартное отклонение (смещ.)" },
        { "Skewness", "Коэффициент асимметрии (As)" },
        { "Kurtosis", "Коэффициент эксцесса (Ex)" }
    };

    auto it = labels.find(key);
    return (it != labels.end()) ? it->second : key;
}

std::string ConsoleUI::getBivariateLabel(const std::string& key) {
    static const std::map<std::string, std::string> labels = {
        { "Pearson", "Коэффициент Пирсона (r)" },
        { "Spearman", "Коэффициент Спирмена (rho)" },
        { "Kendall", "Коэффициент Кендалла (tau_b)" }
    };

    auto it = labels.find(key);
    return (it != labels.end()) ? it->second : key;
}

std::string ConsoleUI::getNormalityLabel(const std::string& key) {
    static const std::map<std::string, std::string> labels = {
        { "JarqueBera", "Харке - Бера" },
        { "PearsonChiSquare", "Хи-квадрат Пирсона" }
    };

    auto it = labels.find(key);
    return (it != labels.end()) ? it->second : key;
}

void ConsoleUI::printSeparator(char fill, char corner) {
    std::cout << corner << std::string(kLineWidth - 2, fill) << corner << "\n";
}

void ConsoleUI::printBoxLine(const std::string& text) {
    int innerWidth = kLineWidth - 4;
    std::cout << "| " << padRight(fitText(text, innerWidth), innerWidth) << " |\n";
}

void ConsoleUI::printErrorNotes(const std::map<std::string, std::string>& errors,
    std::string(*labelResolver)(const std::string&)) {
    if (errors.empty()) {
        return;
    }

    std::cout << "\nПримечания по неприменимым показателям:\n";
    for (const auto& entry : errors) {
        std::string prefix = "  - " + labelResolver(entry.first) + ": ";
        std::vector<std::string> lines = wrapText(prefix + entry.second, kLineWidth);
        for (std::size_t i = 0; i < lines.size(); ++i) {
            if (i > 0) {
                std::cout << "    ";
            }
            std::cout << lines[i] << "\n";
        }
    }
}