#pragma once

#include "..\core\data_sample.h"
#include "i_stat_strategy.h"

class LinearRegression : public IRegressionModel {
public:
    LinearRegression() = default;
    ~LinearRegression() = default;

    RegressionResult calculate(const DataSample& sampleX, const DataSample& sampleY) const override;

private:
    std::string formatFormula(double a, double b) const;
};