#pragma once

#include "../core/data_sample.h"
#include "i_stat_strategy.h"
#include <vector>

class PearsonCorrelation : public IBivariateStat {
public:
    PearsonCorrelation() = default;
    ~PearsonCorrelation() override = default;

    double calculate(const DataSample& sampleX, const DataSample& sampleY) const override;
};

class SpearmanCorrelation : public IBivariateStat {
public:
    SpearmanCorrelation() = default;
    ~SpearmanCorrelation() override = default;

    double calculate(const DataSample& sampleX, const DataSample& sampleY) const override;

private:
    static std::vector<double> computeRanks(const std::vector<double>& values);
};

class KendallCorrelation : public IBivariateStat {
public:
    KendallCorrelation() = default;
    ~KendallCorrelation() override = default;

    double calculate(const DataSample& sampleX, const DataSample& sampleY) const override;
};

class LinearRegression : public IRegressionModel {
public:
    LinearRegression() = default;
    ~LinearRegression() = default;

    RegressionResult calculate(const DataSample& sampleX, const DataSample& sampleY) const override;

private:
    std::string formatFormula(double a, double b) const;
};