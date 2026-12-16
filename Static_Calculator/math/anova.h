#pragma once

#include "i_stat_strategy.h"


class OneWayAnova : public IMultivariateStat {
public:
    explicit OneWayAnova(double alpha = 0.05);
    ~OneWayAnova() override = default;

    AnovaResult calculate(const std::vector<std::reference_wrapper<const DataSample>>& samples) const override;

private:
    double alpha_;
    double calcPValue(double dfBetween, double dfWithin, double fStat) const;

    const double TINY = 10e-30;
    const double EPSILON = 10e-10;
};