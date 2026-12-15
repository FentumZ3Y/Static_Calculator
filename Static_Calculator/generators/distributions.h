#pragma once

#include "i_generator.h"

#include <optional>
#include <random>
#include <string>

class UniformGenerator : public ISampleGenerator {
public:
    UniformGenerator(double minVal, double maxVal,
        std::optional<unsigned int> seed = std::nullopt);
    ~UniformGenerator() override = default;

    DataSample generate(int count, const std::string& sampleName) override;

private:
    double minVal_;
    double maxVal_;
    std::mt19937 engine_;
};

class NormalGenerator : public ISampleGenerator {
public:
    NormalGenerator(double mean, double stdDev,
        std::optional<unsigned int> seed = std::nullopt);
    ~NormalGenerator() override = default;

    DataSample generate(int count, const std::string& sampleName) override;

private:
    double mean_;
    double stdDev_;
    std::mt19937 engine_;
};

class TruncatedNormalGenerator : public ISampleGenerator {
public:
    TruncatedNormalGenerator(double mean, double stdDev,
        double minVal, double maxVal,
        std::optional<unsigned int> seed = std::nullopt);
    ~TruncatedNormalGenerator() override = default;

    DataSample generate(int count, const std::string& sampleName) override;

private:
    static double normalCdf(double z);
    static double inverseNormalCdf(double p);

    double mean_;
    double stdDev_;
    double minVal_;
    double maxVal_;
    double cdfAlpha_;
    double cdfBeta_;
    bool reflected_;
    std::mt19937 engine_;
};