#pragma once

#include "../core/data_sample.h"
#include "i_stat_strategy.h"

class JarqueBeraTest : public INormalityTest {
public:
    explicit JarqueBeraTest(double alpha = 0.05);
    ~JarqueBeraTest() override = default;

    NormalityTestResult calculate(const DataSample& sample) const override;

private:
    double alpha_;
};

class PearsonChiSquareTest : public INormalityTest {
public:
    explicit PearsonChiSquareTest(double alpha = 0.05);
    ~PearsonChiSquareTest() override = default;

    NormalityTestResult calculate(const DataSample& sample) const override;

private:
    static double regularizedGammaQ(double a, double x);

    double alpha_;
};