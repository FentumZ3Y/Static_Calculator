#pragma once

#include "../core/data_sample.h"

class ISampleGenerator {
public:
    static constexpr int MAX_SAMPLE_SIZE = 1000000;

    virtual ~ISampleGenerator() = default;

    virtual DataSample generate(int count, const std::string& sampleName) = 0;
};