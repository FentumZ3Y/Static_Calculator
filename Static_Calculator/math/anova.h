#pragma once

#include <cstddef>
#include <vector>

#include "../core/data_sample.h"
#include "i_stat_strategy.h"



struct AnovaResult {
    double fStat = 0.0;
    double pValue = 1.0;
    std::size_t dfBetween = 0;
    std::size_t dfWithin = 0;
    bool isSignificant = false;
};

class Anova : public IMultivariateStat {
public:
    explicit Anova(double alpha = 0.05);
    ~Anova() override = default;

    AnovaResult calculate(const std::vector<DataSample>& samples) const override;

private:
    double alpha_;
    double calcPValue(double dfBetween, double dfWithin, double fStat) const;

    const double TINY = 10e-30;
    const double EPSILON = 10e-10;
};