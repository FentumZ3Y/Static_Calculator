#include "regressions_stats.h"

#include <algorithm>
#include <iomanip>
#include <numeric>
#include <sstream>
#include <stdexcept>

RegressionResult LinearRegression::calculate(const DataSample& sampleX, const DataSample& sampleY) const {
    const std::vector<double>& x = sampleX.GetSelection();
    const std::vector<double>& y = sampleY.GetSelection();

    if (x.size() != y.size()) {
        throw std::invalid_argument("Для линейной регрессии выборки должны иметь одинаковый размер.");
    }

    int n = static_cast<int>(x.size());
    if (n < 2) {
        throw std::invalid_argument("Для линейной регрессии требуется минимум 2 элемента в каждой выборке.");
    }

    double meanX = 0.0;
    if (auto cached = sampleX.GetCachedStat("Mean"); cached.has_value()) {
        meanX = *cached;
    }
    else {
        meanX = std::accumulate(x.begin(), x.end(), 0.0) / n;
        sampleX.SetCachedStat("Mean", meanX);
    }

    double meanY = 0.0;
    if (auto cached = sampleY.GetCachedStat("Mean"); cached.has_value()) {
        meanY = *cached;
    }
    else {
        meanY = std::accumulate(y.begin(), y.end(), 0.0) / n;
        sampleY.SetCachedStat("Mean", meanY);
    }

    auto cachedSxx = sampleX.GetCachedStat("SumSqDev");
    auto cachedSyy = sampleY.GetCachedStat("SumSqDev");
    bool needSxx = !cachedSxx.has_value();
    bool needSyy = !cachedSyy.has_value();

    double sxx = cachedSxx.value_or(0.0);
    double syy = cachedSyy.value_or(0.0);
    double sxy = 0.0;

    for (int i = 0; i < n; ++i) {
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

    if (sxx <= 0.0) {
        throw std::domain_error("Линейная регрессия не определена: выборка X имеет нулевую дисперсию.");
    }

    double a = sxy / sxx;
    double b = meanY - a * meanX;

    RegressionResult res;
    res.coefficients = { b, a };
    res.formula = formatFormula(a, b);

    if (syy <= 0.0) {
        res.rSquared = 1.0;
    }
    else {
        double r = sxy / (std::sqrt(sxx) * std::sqrt(syy));
        res.rSquared = std::clamp(r * r, 0.0, 1.0);
    }

    return res;
}

std::string LinearRegression::formatFormula(double a, double b) const {
    constexpr double kZeroEps = 1e-9;

    std::ostringstream out;
    out << std::fixed << std::setprecision(4) << "y = ";

    if (std::abs(a) < kZeroEps) {
        double cleanB = (std::abs(b) < kZeroEps) ? 0.0 : b;
        out << cleanB;
        return out.str();
    }

    out << a << "*x";

    if (std::abs(b) >= kZeroEps) {
        if (b > 0.0) {
            out << " + " << b;
        }
        else {
            out << " - " << std::abs(b);
        }
    }

    return out.str();
}