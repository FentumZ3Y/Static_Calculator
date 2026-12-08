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
    // binCount == 0 — автоматическое разбиение по формуле Стёрджеса
    explicit PearsonChiSquareTest(double alpha = 0.05, int binCount = 0);
    ~PearsonChiSquareTest() override = default;

    NormalityTestResult calculate(const DataSample& sample) const override;

private:
    static double normalCdf(double z);
    static double regularizedGammaQ(double a, double x);

    double alpha_;
    int binCount_;
};