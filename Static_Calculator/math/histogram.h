#pragma once

#include "../core/data_sample.h"
#include "i_stat_strategy.h"

class HistogramBuilder {
public:
    // binCount == 0 — автоматический расчёт числа интервалов по формуле Стёрджеса
    explicit HistogramBuilder(int binCount = 0);

    HistogramResult build(const DataSample& sample) const;

private:
    int binCount_;
};