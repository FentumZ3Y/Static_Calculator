#pragma once

#include "../core/data_sample.h"


class IDataFileHandler {
public:
    static constexpr int MAX_SAMPLE_SIZE = 1000000;

    virtual ~IDataFileHandler() = default;

    virtual DataSample load(const std::string& path,
        const std::string& sampleName = "") const = 0;
    virtual void save(const DataSample& sample, const std::string& path) const = 0;
};