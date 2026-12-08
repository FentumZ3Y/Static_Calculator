#include "normality_tests.h"
#include "descriptive_stats.h"
#include "histogram.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

JarqueBeraTest::JarqueBeraTest(double alpha) : alpha_(alpha) {
    if (alpha <= 0.0 || alpha >= 1.0) {
        throw std::invalid_argument("Уровень значимости alpha должен лежать в интервале (0; 1).");
    }
}

NormalityTestResult JarqueBeraTest::calculate(const DataSample& sample) const {
    int n = static_cast<int>(sample.GetSelection().size());
    if (n < 4) {
        throw std::invalid_argument("Для теста Харке-Бера требуется минимум 4 элемента.");
    }

    double skew = SkewnessStat().calculate(sample);
    double kurt = KurtosisStat().calculate(sample);

    double jb = (n / 6.0) * (skew * skew + (kurt * kurt) / 4.0);
    double pValue = std::clamp(std::exp(-jb / 2.0), 0.0, 1.0);

    NormalityTestResult res;
    res.testName = "Тест Харке-Бера";
    res.statistic = jb;
    res.pValue = pValue;
    res.alpha = alpha_;
    res.degreesOfFreedom = 2;
    res.isNormal = (pValue >= alpha_);
    return res;
}

PearsonChiSquareTest::PearsonChiSquareTest(double alpha, int binCount)
    : alpha_(alpha), binCount_(binCount) {
    if (alpha <= 0.0 || alpha >= 1.0) {
        throw std::invalid_argument("Уровень значимости alpha должен лежать в интервале (0; 1).");
    }
    if (binCount < 0 || (binCount > 0 && binCount < 4)) {
        throw std::invalid_argument("Для критерия хи-квадрат число интервалов должно быть 0 или >= 4.");
    }
}

NormalityTestResult PearsonChiSquareTest::calculate(const DataSample& sample) const {
    int n = static_cast<int>(sample.GetSelection().size());
    if (n < 20) {
        throw std::invalid_argument("Для критерия хи-квадрат Пирсона требуется минимум 20 элементов.");
    }

    double mean = MeanStat().calculate(sample);
    double stdDev = StdDevStat(true).calculate(sample);
    if (stdDev <= 0.0) {
        throw std::domain_error("Критерий хи-квадрат не определён: нулевая дисперсия выборки.");
    }

    HistogramResult hist = HistogramBuilder(binCount_).build(sample);
    int k = static_cast<int>(hist.bins.size());

    std::vector<double> observed(k);
    std::vector<double> expected(k);

    for (int i = 0; i < k; ++i) {
        observed[i] = static_cast<double>(hist.bins[i].count);

        double prob = 0.0;
        if (i == 0) {
            double zUpper = (hist.bins[i].upperBound - mean) / stdDev;
            prob = normalCdf(zUpper);
        }
        else if (i == k - 1) {
            double zLower = (hist.bins[i].lowerBound - mean) / stdDev;
            prob = 1.0 - normalCdf(zLower);
        }
        else {
            double zLower = (hist.bins[i].lowerBound - mean) / stdDev;
            double zUpper = (hist.bins[i].upperBound - mean) / stdDev;
            prob = normalCdf(zUpper) - normalCdf(zLower);
        }

        expected[i] = n * prob;
    }

    // Объединение малочисленных интервалов, чтобы в каждом ожидаемая частота была >= 5
    std::vector<double> mergedObs;
    std::vector<double> mergedExp;

    double accObs = 0.0;
    double accExp = 0.0;
    for (int i = 0; i < k; ++i) {
        accObs += observed[i];
        accExp += expected[i];
        if (accExp >= 5.0) {
            mergedObs.push_back(accObs);
            mergedExp.push_back(accExp);
            accObs = 0.0;
            accExp = 0.0;
        }
    }

    if (accExp > 0.0 || accObs > 0.0) {
        if (!mergedExp.empty()) {
            mergedObs.back() += accObs;
            mergedExp.back() += accExp;
        }
        else {
            mergedObs.push_back(accObs);
            mergedExp.push_back(accExp);
        }
    }

    int m = static_cast<int>(mergedExp.size());
    if (m < 4) {
        throw std::domain_error("Недостаточно интервалов после объединения (нужно минимум 4 для df >= 1).");
    }

    double chi2 = 0.0;
    for (int i = 0; i < m; ++i) {
        double diff = mergedObs[i] - mergedExp[i];
        chi2 += (diff * diff) / mergedExp[i];
    }

    int df = m - 3;
    double pValue = regularizedGammaQ(df * 0.5, chi2 * 0.5);

    NormalityTestResult res;
    res.testName = "Критерий хи-квадрат Пирсона";
    res.statistic = chi2;
    res.pValue = pValue;
    res.alpha = alpha_;
    res.degreesOfFreedom = df;
    res.isNormal = (pValue >= alpha_);
    return res;
}

double PearsonChiSquareTest::normalCdf(double z) {
    return 0.5 * (1.0 + std::erf(z / std::sqrt(2.0)));
}

double PearsonChiSquareTest::regularizedGammaQ(double a, double x) {
    if (x <= 0.0) {
        return 1.0;
    }

    int maxIter = 200;
    double eps = 1e-12;
    double fpMin = 1e-30;

    // Разложение в степенной ряд для P(a, x), затем Q = 1 - P
    if (x < a + 1.0) {
        double ap = a;
        double term = 1.0 / a;
        double sum = term;
        for (int iter = 1; iter <= maxIter; ++iter) {
            ap += 1.0;
            term *= x / ap;
            sum += term;
            if (std::abs(term) < std::abs(sum) * eps) {
                break;
            }
        }
        double p = sum * std::exp(-x + a * std::log(x) - std::lgamma(a));
        return std::clamp(1.0 - p, 0.0, 1.0);
    }

    // Модифицированный алгоритм Ленца для цепной дроби Q(a, x)
    double b = x + 1.0 - a;
    double c = 1.0 / fpMin;
    double d = 1.0 / b;
    double h = d;

    for (int iter = 1; iter <= maxIter; ++iter) {
        double an = -iter * (iter - a);
        b += 2.0;
        d = an * d + b;
        if (std::abs(d) < fpMin) {
            d = fpMin;
        }
        c = b + an / c;
        if (std::abs(c) < fpMin) {
            c = fpMin;
        }
        d = 1.0 / d;
        double delta = d * c;
        h *= delta;
        if (std::abs(delta - 1.0) < eps) {
            break;
        }
    }

    double q = std::exp(-x + a * std::log(x) - std::lgamma(a)) * h;
    return std::clamp(q, 0.0, 1.0);
}