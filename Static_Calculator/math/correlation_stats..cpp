#include "correlation_stats.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <vector>

double PearsonCorrelation::calculate(const DataSample& sampleX, const DataSample& sampleY) const {
    const std::vector<double>& x = sampleX.GetSelection();
    const std::vector<double>& y = sampleY.GetSelection();

    if (x.size() != y.size()) {
        throw std::invalid_argument(
            "Для расчёта корреляции Пирсона выборки должны иметь одинаковый размер.");
    }

    // уже проверено, что у них одинаковый размер
    int n = x.size();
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


std::vector<double> SpearmanCorrelation::computeRanks(const std::vector<double>& values) {
    int n = values.size();
    std::vector<int> indices(n);
    std::iota(indices.begin(), indices.end(), int{ 0 });

    std::sort(indices.begin(), indices.end(),
        [&values](int lhs, int rhs) {
            return values[lhs] < values[rhs];
        });

    std::vector<double> ranks(n);
    int i = 0;
    while (i < n) {
        int j = i + 1;
        while (j < n && values[indices[j]] == values[indices[i]]) {
            j++;
        }

        // Для равных элементов берётся средний ранг
        double avgRank = (static_cast<double>(i + 1) + static_cast<double>(j)) / 2.0;
        for (int k = i; k < j; ++k) {
            ranks[indices[k]] = avgRank;
        }
        i = j;
    }

    return ranks;
}

double SpearmanCorrelation::calculate(const DataSample& sampleX, const DataSample& sampleY) const {
    const std::vector<double>& x = sampleX.GetSelection();
    const std::vector<double>& y = sampleY.GetSelection();

    if (x.size() != y.size()) {
        throw std::invalid_argument("Для расчёта корреляции Спирмена выборки должны иметь одинаковый размер.");
    }

    int n = x.size();
    if (n < 2) {
        throw std::invalid_argument("Для расчёта корреляции Спирмена требуется минимум 2 элемента в каждой выборке.");
    }

     std::vector<double> ranksX = computeRanks(x);
     std::vector<double> ranksY = computeRanks(y);

    // Сумма рангов от 1 до n всегда равна n*(n+1)/2
    double meanRank = static_cast<double>(n + 1) / 2.0;

    double sxy = 0.0;
    double sxx = 0.0;
    double syy = 0.0;

    for (int i = 0; i < n; ++i) {
        double dx = ranksX[i] - meanRank;
        double dy = ranksY[i] - meanRank;
        sxy += dx * dy;
        sxx += dx * dx;
        syy += dy * dy;
    }

    if (sxx == 0.0 || syy == 0.0) {
        throw std::domain_error("Корреляция Спирмена не определена: одна из выборок состоит из одинаковых значений.");
    }

    const double rho = sxy / (std::sqrt(sxx) * std::sqrt(syy));
    return std::clamp(rho, -1.0, 1.0);
}


double KendallCorrelation::calculate(const DataSample& sampleX, const DataSample& sampleY) const {
    const std::vector<double>& x = sampleX.GetSelection();
    const std::vector<double>& y = sampleY.GetSelection();

    if (x.size() != y.size()) {
        throw std::invalid_argument("Для расчёта корреляции Кендалла выборки должны иметь одинаковый размер.");
    }

    const std::size_t n = x.size();
    if (n < 2) {
        throw std::invalid_argument("Для расчёта корреляции Кендалла требуется минимум 2 элемента в каждой выборке.");
    }

    int concordant = 0;
    int discordant = 0;
    int tiesX = 0;
    int tiesY = 0;

    for (int i = 0; i < n - 1; i++) {
        for (int j = i + 1; j < n; j++) {
            double dx = x[i] - x[j];
            double dy = y[i] - y[j];

            if (dx == 0.0 && dy == 0.0) {
                continue;
            }
            if (dx == 0.0) {
                tiesX++;
            }
            else if (dy == 0.0) {
                tiesY++;
            }
            else if ((dx > 0.0) == (dy > 0.0)) {
                concordant++;
            }
            else {
                discordant++;
            }
        }
    }

    double denX = concordant + discordant + tiesX;
    double denY = concordant + discordant + tiesY;

    if (denX == 0 || denY == 0) {
        throw std::domain_error("Корреляция Кендалла не определена: одна из выборок состоит из одинаковых значений.");
    }

    double numerator = concordant - discordant;
    double denominator = std::sqrt(denX) * std::sqrt(denY);

    const double tau = numerator / denominator;
    return std::clamp(tau, -1.0, 1.0);
}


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