#include "correlation_stats.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <vector>

double PearsonCorrelation::calculate(const DataSample& sampleX, const DataSample& sampleY) const {
    const std::vector<double>& x = sampleX.GetSelection();
    const std::vector<double>& y = sampleY.GetSelection();

    if (x.size() != y.size()) {
        throw std::invalid_argument(
            "Для расчёта корреляции Пирсона выборки должны иметь одинаковый размер.");
    }

    int n = std::min(x.size(), y.size());
    if (n < 2) {
        throw std::invalid_argument(
            "Для расчёта корреляции Пирсона требуется минимум 2 элемента в каждой выборке.");
    }

    double meanX = 0.0;
    if (sampleX.GetCachedStat("Mean").has_value()) {
        meanX = *sampleX.GetCachedStat("Mean");
    }
    else {
        meanX = std::accumulate(x.begin(), x.end(), 0.0) / static_cast<double>(n);
        sampleX.SetCachedStat("Mean", meanX);
    }

    double meanY = 0.0;
    if (sampleY.GetCachedStat("Mean").has_value()) {
        meanY = *sampleY.GetCachedStat("Mean");
    }
    else {
        meanY = std::accumulate(y.begin(), y.end(), 0.0) / static_cast<double>(n);
        sampleY.SetCachedStat("Mean", meanY);
    }

    auto cachedSxx = sampleX.GetCachedStat("SumSqDev");
    auto cachedSyy = sampleY.GetCachedStat("SumSqDev");
    bool needSxx = !cachedSxx.has_value();
    bool needSyy = !cachedSyy.has_value();

    double sxx = cachedSxx.value_or(0.0);
    double syy = cachedSyy.value_or(0.0);
    double sxy = 0.0;

    for (int i = 0; i < n; i++) {
        double dx = x[i] - meanX;
        double dy = y[i] - meanY;
        sxy += dx * dy;
        if (needSxx) {
            sxx += dx * dx;
        }
        if (needSyy) {
            syy += dy * dy;
        }
    }

    if (needSxx) {
        sampleX.SetCachedStat("SumSqDev", sxx);
    }
    if (needSyy) {
        sampleY.SetCachedStat("SumSqDev", syy);
    }

    if (sxx <= 0.0 || syy <= 0.0) {
        throw std::domain_error(
            "Корреляция Пирсона не определена: одна из выборок имеет нулевую дисперсию.");
    }

    const double r = sxy / (std::sqrt(sxx) * std::sqrt(syy));
    return std::clamp(r, -1.0, 1.0);
}