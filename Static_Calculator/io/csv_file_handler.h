#pragma once

#include "i_file_handler.h"


class CsvFileHandler : public IDataFileHandler {
public:
    explicit CsvFileHandler(char delimiter = ',', bool autoDetectDelimiter = true);
    ~CsvFileHandler() override = default;

    DataSample load(const std::string& path,
        const std::string& sampleName = "") const override;
    void save(const DataSample& sample, const std::string& path) const override;

    char getDelimiter() const noexcept;

private:
    enum class ParseStatus {
        Ok,
        NonFinite,
        Invalid
    };

    static std::string trim(const std::string& text);
    static void stripUtf8Bom(std::string& line);
    static void stripTrailingCr(std::string& line);
    static std::vector<std::string> splitLine(const std::string& line, char delimiter);
    static ParseStatus parseDoubleToken(const std::string& token, double& outValue);
    static std::string deriveSampleName(const std::string& path);

    char delimiter_;
    bool autoDetectDelimiter_;
};