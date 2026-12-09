#pragma once

#include <stdexcept>
#include <string>

// Нарушение математических инвариантов, размеров выборок и параметров распределений
class MathDomainException : public std::logic_error {
public:
    explicit MathDomainException(const std::string& message)
        : std::logic_error(message) {}
};

// Ошибки хранилища выборок (выборка не найдена, дубликат имени, нет активной выборки)
class DatasetException : public std::logic_error {
public:
    explicit DatasetException(const std::string& message)
        : std::logic_error(message) {}
};

// Ошибки открытия, создания или записи файлов
class FileIOException : public std::runtime_error {
public:
    explicit FileIOException(const std::string& message)
        : std::runtime_error(message) {}
};

// Ошибки содержимого и парсинга файлов (пустой файл, некорректные токены, битый CSV/TXT)
class FileFormatException : public FileIOException {
public:
    explicit FileFormatException(const std::string& message)
        : FileIOException(message) {
    }
};