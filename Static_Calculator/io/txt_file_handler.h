#pragma once

#include "i_file_handler.h"


class TxtFileHandler : public IDataFileHandler {
public:
    TxtFileHandler() = default;
    ~TxtFileHandler() override = default;

    DataSample load(const std::string& path,
        const std::string& sampleName = "") const override;
    void save(const DataSample& sample, const std::string& path) const override;

    void saveReport(const std::string& path, const std::string& reportContent) const;

private:
    enum class ParseStatus {
        Ok,
        NonFinite,
        Invalid
    };

    static std::string trim(const std::string& text);
    static void stripUtf8Bom(std::string& line);
    static void stripTrailingCr(std::string& line);
    static ParseStatus parseDoubleToken(const std::string& token, double& outValue);
    static std::string deriveSampleName(const std::string& path);
};