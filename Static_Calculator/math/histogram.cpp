#include "histogram.h"
#include "descriptive_stats.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

HistogramBuilder::HistogramBuilder(int binCount) : binCount_(binCount) {
    if (binCount < 0) {
        throw std::invalid_argument("Количество интервалов не может быть отрицательным.");
    }
}

HistogramResult HistogramBuilder::build(const DataSample& sample) const {
    const std::vector<double>& data = sample.GetSelection();
    int n = static_cast<int>(data.size());
    if (n < 2) {
        throw std::invalid_argument("Для построения интервального ряда требуется минимум 2 элемента.");
    }

    double minVal = MinStat().calculate(sample);
    double maxVal = MaxStat().calculate(sample);
    if (maxVal <= minVal) {
        throw std::domain_error("Невозможно построить интервальный ряд: все элементы выборки одинаковы.");
    }

    int k = (binCount_ > 0) ? binCount_ : std::max(1, 1 + static_cast<int>(std::floor(std::log2(n))));

    double width = (maxVal - minVal) / k;

    HistogramResult result;
    result.binWidth = width;
    result.totalCount = n;
    result.bins.resize(k);

    for (int i = 0; i < k; ++i) {
        result.bins[i].lowerBound = minVal + i * width;
        result.bins[i].upperBound = (i == k - 1) ? maxVal : (minVal + (i + 1) * width);
    }

    for (int i = 0; i < n; ++i) {
        int idx = static_cast<int>((data[i] - minVal) / width);
        if (idx < 0) {
            idx = 0;
        }
        else if (idx >= k) {
            idx = k - 1;
        }
        ++result.bins[idx].count;
    }

    for (int i = 0; i < k; ++i) {
        result.bins[i].relativeFrequency = static_cast<double>(result.bins[i].count) / n;
    }

    return result;
}