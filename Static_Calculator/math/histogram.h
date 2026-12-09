#pragma once

#include "i_stat_strategy.h"

class HistogramBuilder {
public:
    explicit HistogramBuilder();

    HistogramResult build(const DataSample& sample) const;
};