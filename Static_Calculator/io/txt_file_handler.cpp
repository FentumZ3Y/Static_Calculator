#include "txt_file_handler.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <sstream>
#include <utility>

DataSample TxtFileHandler::load(const std::string& path,
    const std::string& sampleName) const {
    if (trim(path).empty()) {
        throw FileIOException("Путь к TXT-файлу не может быть пустым.");
    }

    std::filesystem::path fsPath;
    try {
        fsPath = std::filesystem::path(path);
    }
    catch (const std::filesystem::filesystem_error&) {
        throw FileIOException("Некорректный путь к TXT-файлу: \"" + path + "\".");
    }

    std::ifstream in(fsPath);
    if (!in.is_open()) {
        throw FileIOException("Не удалось открыть TXT-файл для чтения: \"" + path + "\".");
    }

    std::vector<double> values;
    std::string line;
    int lineNumber = 0;

    while (std::getline(in, line)) {
        ++lineNumber;
        if (lineNumber == 1) {
            stripUtf8Bom(line);
        }
        stripTrailingCr(line);

        std::istringstream lineStream(line);
        std::string token;
        while (lineStream >> token) {
            double val = 0.0;
            ParseStatus status = parseDoubleToken(token, val);
            if (status == ParseStatus::NonFinite) {
                throw FileFormatException(
                    "Недопустимое нечисловое или бесконечное значение \"" + token +
                    "\" в строке " + std::to_string(lineNumber) + " TXT-файла.");
            }
            if (status == ParseStatus::Invalid) {
                throw FileFormatException(
                    "Некорректный числовой токен \"" + token +
                    "\" в строке " + std::to_string(lineNumber) + " TXT-файла.");
            }

            if (static_cast<int>(values.size()) >= MAX_SAMPLE_SIZE) {
                throw FileFormatException(
                    "Объём выборки в TXT-файле превышает допустимый предел (1 000 000 элементов).");
            }

            values.push_back(val);
        }
    }

    if (in.bad()) {
        throw FileIOException("Ошибка ввода-вывода при чтении TXT-файла: \"" + path + "\".");
    }
    if (values.empty()) {
        throw FileFormatException("TXT-файл не содержит числовых данных: \"" + path + "\".");
    }

    std::string finalName = trim(sampleName);
    if (finalName.empty()) {
        finalName = deriveSampleName(path);
    }

    return DataSample(std::move(values), std::move(finalName));
}

void TxtFileHandler::save(const DataSample& sample, const std::string& path) const {
    if (trim(path).empty()) {
        throw FileIOException("Путь для сохранения TXT-файла не может быть пустым.");
    }

    std::filesystem::path fsPath;
    try {
        fsPath = std::filesystem::path(path);
    }
    catch (const std::filesystem::filesystem_error&) {
        throw FileIOException("Некорректный путь для сохранения TXT-файла: \"" + path + "\".");
    }

    std::ofstream out(fsPath);
    if (!out.is_open()) {
        throw FileIOException("Не удалось открыть TXT-файл для записи: \"" + path + "\".");
    }

    out.imbue(std::locale::classic());
    out << std::setprecision(15);

    const std::vector<double>& data = sample.GetSelection();
    for (double value : data) {
        out << value << '\n';
    }

    out.flush();
    if (!out.good()) {
        throw FileIOException("Ошибка записи данных в TXT-файл: \"" + path + "\".");
    }
}

void TxtFileHandler::saveReport(const std::string& path,
    const std::string& reportContent) const {
    if (trim(path).empty()) {
        throw FileIOException("Путь для сохранения отчёта не может быть пустым.");
    }

    std::filesystem::path fsPath;
    try {
        fsPath = std::filesystem::path(path);
    }
    catch (const std::filesystem::filesystem_error&) {
        throw FileIOException("Некорректный путь для сохранения отчёта: \"" + path + "\".");
    }

    std::ofstream out(fsPath);
    if (!out.is_open()) {
        throw FileIOException("Не удалось открыть файл отчёта для записи: \"" + path + "\".");
    }

    out << reportContent;
    out.flush();
    if (!out.good()) {
        throw FileIOException("Ошибка записи итогового отчёта в файл: \"" + path + "\".");
    }
}

std::string TxtFileHandler::trim(const std::string& text) {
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

void TxtFileHandler::stripUtf8Bom(std::string& line) {
    if (line.size() >= 3 &&
        static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {
        line.erase(0, 3);
    }
}

void TxtFileHandler::stripTrailingCr(std::string& line) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
}

TxtFileHandler::ParseStatus TxtFileHandler::parseDoubleToken(const std::string& token,
    double& outValue) {
    std::string lower = token;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
        });
    if (lower == "nan" || lower == "+nan" || lower == "-nan" ||
        lower == "inf" || lower == "+inf" || lower == "-inf" ||
        lower == "infinity" || lower == "+infinity" || lower == "-infinity") {
        return ParseStatus::NonFinite;
    }

    std::istringstream iss(token);
    iss.imbue(std::locale::classic());

    double value = 0.0;
    if (!(iss >> value)) {
        return ParseStatus::Invalid;
    }

    char extra = '\0';
    if (iss >> extra) {
        return ParseStatus::Invalid;
    }

    if (!std::isfinite(value)) {
        return ParseStatus::NonFinite;
    }

    outValue = value;
    return ParseStatus::Ok;
}

std::string TxtFileHandler::deriveSampleName(const std::string& path) {
    try {
        std::string stem = trim(std::filesystem::path(path).stem().string());
        if (!stem.empty()) {
            return stem;
        }
    }
    catch (const std::filesystem::filesystem_error&) {
    }
    return "Sample";
}