#include "csv_file_handler.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <sstream>
#include <utility>

CsvFileHandler::CsvFileHandler(char delimiter, bool autoDetectDelimiter)
    : delimiter_(delimiter), autoDetectDelimiter_(autoDetectDelimiter) {
    unsigned char ch = static_cast<unsigned char>(delimiter);
    if (delimiter == '\0' || std::isspace(ch) != 0 || std::isdigit(ch) != 0 ||
        delimiter == '.' || delimiter == '+' || delimiter == '-') {
        throw std::invalid_argument("Недопустимый символ-разделитель для CSV-файла.");
    }
}

char CsvFileHandler::getDelimiter() const noexcept {
    return delimiter_;
}

DataSample CsvFileHandler::load(const std::string& path,
    const std::string& sampleName) const {
    if (trim(path).empty()) {
        throw FileIOException("Путь к CSV-файлу не может быть пустым.");
    }

    std::filesystem::path fsPath;
    try {
        fsPath = std::filesystem::path(path);
    }
    catch (const std::filesystem::filesystem_error&) {
        throw FileIOException("Некорректный путь к CSV-файлу: \"" + path + "\".");
    }

    std::ifstream in(fsPath);
    if (!in.is_open()) {
        throw FileIOException("Не удалось открыть CSV-файл для чтения: \"" + path + "\".");
    }

    std::vector<double> values;
    std::string line;
    std::string headerName;

    int lineNumber = 0;
    bool firstNonEmptySeen = false;
    char activeDelimiter = delimiter_;
    bool delimiterLocked = !autoDetectDelimiter_;

    while (std::getline(in, line)) {
        ++lineNumber;
        if (lineNumber == 1) {
            stripUtf8Bom(line);
        }
        stripTrailingCr(line);

        if (trim(line).empty()) {
            continue;
        }

        if (!delimiterLocked) {
            bool hasSemicolon = (line.find(';') != std::string::npos);
            bool hasComma = (line.find(',') != std::string::npos);
            if (hasSemicolon && !hasComma) {
                activeDelimiter = ';';
                delimiterLocked = true;
            }
            else if (hasComma) {
                activeDelimiter = ',';
                delimiterLocked = true;
            }
        }

        std::vector<std::string> cells = splitLine(line, activeDelimiter);
        std::vector<double> rowValues;
        rowValues.reserve(cells.size());

        bool hasEmptyCell = false;
        bool hasNonFinite = false;
        bool hasInvalid = false;
        int validCount = 0;
        std::string firstBadToken;

        for (const std::string& rawCell : cells) {
            std::string cell = trim(rawCell);
            if (cell.empty()) {
                hasEmptyCell = true;
                break;
            }

            double val = 0.0;
            ParseStatus status = parseDoubleToken(cell, val);
            if (status == ParseStatus::Ok) {
                rowValues.push_back(val);
                ++validCount;
            }
            else if (status == ParseStatus::NonFinite) {
                hasNonFinite = true;
                firstBadToken = cell;
                break;
            }
            else {
                hasInvalid = true;
                if (firstBadToken.empty()) {
                    firstBadToken = cell;
                }
            }
        }

        if (!firstNonEmptySeen) {
            firstNonEmptySeen = true;

            // Первая непустая строка считается заголовком, если в ней нет пустых ячеек,
            // нет NaN/Inf и ни одна ячейка не является числом
            if (!hasEmptyCell && !hasNonFinite && hasInvalid && validCount == 0) {
                if (cells.size() == 1) {
                    std::string candidate = trim(cells[0]);
                    if (candidate.size() >= 2 &&
                        candidate.front() == '"' && candidate.back() == '"') {
                        candidate = trim(candidate.substr(1, candidate.size() - 2));
                    }
                    headerName = candidate;
                }
                continue;
            }
        }

        if (hasEmptyCell) {
            throw FileFormatException(
                "Обнаружена пустая ячейка (пропуск данных) в строке " +
                std::to_string(lineNumber) + " CSV-файла.");
        }
        if (hasNonFinite) {
            throw FileFormatException(
                "Недопустимое нечисловое или бесконечное значение \"" + firstBadToken +
                "\" в строке " + std::to_string(lineNumber) + " CSV-файла.");
        }
        if (hasInvalid) {
            throw FileFormatException(
                "Некорректный числовой токен \"" + firstBadToken +
                "\" в строке " + std::to_string(lineNumber) + " CSV-файла.");
        }

        if (static_cast<int>(values.size() + rowValues.size()) > MAX_SAMPLE_SIZE) {
            throw FileFormatException(
                "Объём выборки в CSV-файле превышает допустимый предел (1 000 000 элементов).");
        }

        values.insert(values.end(), rowValues.begin(), rowValues.end());
    }

    if (in.bad()) {
        throw FileIOException("Ошибка ввода-вывода при чтении CSV-файла: \"" + path + "\".");
    }
    if (values.empty()) {
        throw FileFormatException("CSV-файл не содержит числовых данных: \"" + path + "\".");
    }

    std::string finalName = trim(sampleName);
    if (finalName.empty()) {
        finalName = !headerName.empty() ? headerName : deriveSampleName(path);
    }

    return DataSample(std::move(values), std::move(finalName));
}

void CsvFileHandler::save(const DataSample& sample, const std::string& path) const {
    if (trim(path).empty()) {
        throw FileIOException("Путь для сохранения CSV-файла не может быть пустым.");
    }

    std::filesystem::path fsPath;
    try {
        fsPath = std::filesystem::path(path);
    }
    catch (const std::filesystem::filesystem_error&) {
        throw FileIOException("Некорректный путь для сохранения CSV-файла: \"" + path + "\".");
    }

    std::ofstream out(fsPath);
    if (!out.is_open()) {
        throw FileIOException("Не удалось открыть CSV-файл для записи: \"" + path + "\".");
    }

    out.imbue(std::locale::classic());
    out << std::setprecision(15);

    // Записываем имя выборки заголовком, только если оно не спутается с числом при чтении
    const std::string& name = sample.GetName();
    double dummy = 0.0;
    if (!trim(name).empty() &&
        parseDoubleToken(trim(name), dummy) == ParseStatus::Invalid &&
        name.find(delimiter_) == std::string::npos &&
        name.find('\n') == std::string::npos &&
        name.find('\r') == std::string::npos) {
        out << name << '\n';
    }

    const std::vector<double>& data = sample.GetSelection();
    for (double value : data) {
        out << value << '\n';
    }

    out.flush();
    if (!out.good()) {
        throw FileIOException("Ошибка записи данных в CSV-файл: \"" + path + "\".");
    }
}

std::string CsvFileHandler::trim(const std::string& text) {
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

void CsvFileHandler::stripUtf8Bom(std::string& line) {
    if (line.size() >= 3 &&
        static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {
        line.erase(0, 3);
    }
}

void CsvFileHandler::stripTrailingCr(std::string& line) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
}

std::vector<std::string> CsvFileHandler::splitLine(const std::string& line, char delimiter) {
    std::vector<std::string> cells;
    std::size_t start = 0;

    while (true) {
        std::size_t pos = line.find(delimiter, start);
        if (pos == std::string::npos) {
            cells.push_back(line.substr(start));
            break;
        }
        cells.push_back(line.substr(start, pos - start));
        start = pos + 1;
    }

    return cells;
}

CsvFileHandler::ParseStatus CsvFileHandler::parseDoubleToken(const std::string& token,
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

std::string CsvFileHandler::deriveSampleName(const std::string& path) {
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