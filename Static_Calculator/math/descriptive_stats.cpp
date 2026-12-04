#include "descriptive_stats.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

double MinStat::calculate(const DataSample& sample) const {
    if (auto cached = sample.GetCachedStat("Min"); cached.has_value()) {
        return *cached;
    }

    const std::vector<double>& data = sample.GetSelection();
    if (data.empty()) {
        throw std::invalid_argument("Невозможно найти минимум пустой выборки.");
    }

    double minVal = *std::min_element(data.begin(), data.end());
    sample.SetCachedStat("Min", minVal);
    return minVal;
}

double MaxStat::calculate(const DataSample& sample) const {
    if (auto cached = sample.GetCachedStat("Max"); cached.has_value()) {
        return *cached;
    }

    const std::vector<double>& data = sample.GetSelection();
    if (data.empty()) {
        throw std::invalid_argument("Невозможно найти максимум пустой выборки.");
    }

    double maxVal = *std::max_element(data.begin(), data.end());
    sample.SetCachedStat("Max", maxVal);
    return maxVal;
}

double RangeStat::calculate(const DataSample& sample) const {
    if (auto cached = sample.GetCachedStat("Range"); cached.has_value()) {
        return *cached;
    }

    double range = MaxStat().calculate(sample) - MinStat().calculate(sample);
    sample.SetCachedStat("Range", range);
    return range;
}

double MeanStat::calculate(const DataSample& sample) const {
    if (auto cached = sample.GetCachedStat("Mean"); cached.has_value()) {
        return *cached;
    }

    const std::vector<double>& data = sample.GetSelection();
    if (data.empty()) {
        throw std::invalid_argument("Невозможно найти среднее пустой выборки.");
    }

    double sum = std::accumulate(data.begin(), data.end(), 0.0);
    double mean = sum / static_cast<int>(data.size());
    sample.SetCachedStat("Mean", mean);
    return mean;
}

double MedianStat::calculate(const DataSample& sample) const {
    if (auto cached = sample.GetCachedStat("Median"); cached.has_value()) {
        return *cached;
    }

    const std::vector<double>& sorted = sample.GetSortSelection();
    int n = static_cast<int>(sorted.size());
    if (n == 0) {
        throw std::invalid_argument("Невозможно найти медиану пустой выборки.");
    }

    double median = 0.0;
    if (n % 2 == 1) {
        median = sorted[n / 2];
    }
    else {
        median = (sorted[n / 2 - 1] + sorted[n / 2]) / 2.0;
    }

    sample.SetCachedStat("Median", median);
    return median;
}

double ModeStat::calculate(const DataSample& sample) const {
    if (auto cached = sample.GetCachedStat("Mode"); cached.has_value()) {
        return *cached;
    }

    const std::vector<double>& data = sample.GetSelection();
    int n = static_cast<int>(data.size());
    if (n == 0) {
        throw std::invalid_argument("Невозможно найти моду пустой выборки.");
    }

    std::map<double, int> frequencies;
    for (int i = 0; i < n; ++i) {
        ++frequencies[data[i]];
    }

    double mode = data[0];
    int maxFreq = 0;
    for (auto& [value, count] : frequencies) {
        if (count > maxFreq) {
            maxFreq = count;
            mode = value;
        }
    }

    if (n > 1 && maxFreq == 1) {
        throw std::domain_error("Мода не определена: все элементы выборки уникальны.");
    }

    sample.SetCachedStat("Mode", mode);
    return mode;
}

QuartileStat::QuartileStat(int quartile) : quartile_(quartile) {
    if (quartile < 1 || quartile > 3) {
        throw std::out_of_range("Номер квартиля должен быть равен 1, 2 или 3.");
    }
}

double QuartileStat::calculate(const DataSample& sample) const {
    std::string key = "Q" + std::to_string(quartile_);
    if (auto cached = sample.GetCachedStat(key); cached.has_value()) {
        return *cached;
    }

    const std::vector<double>& sorted = sample.GetSortSelection();
    int n = static_cast<int>(sorted.size());
    if (n == 0) {
        throw std::invalid_argument("Невозможно вычислить квартиль пустой выборки.");
    }

    double pos = (quartile_ * 0.25) * (n - 1);
    int lower = static_cast<int>(std::floor(pos));
    int upper = static_cast<int>(std::ceil(pos));

    double q = sorted[lower];
    if (lower != upper) {
        double weight = pos - lower;
        q = sorted[lower] + weight * (sorted[upper] - sorted[lower]);
    }

    sample.SetCachedStat(key, q);
    return q;
}

double IqrStat::calculate(const DataSample& sample) const {
    if (auto cached = sample.GetCachedStat("IQR"); cached.has_value()) {
        return *cached;
    }

    double iqr = QuartileStat(3).calculate(sample) - QuartileStat(1).calculate(sample);
    sample.SetCachedStat("IQR", iqr);
    return iqr;
}

VarianceStat::VarianceStat(bool unbiased) : unbiased_(unbiased) {}

double VarianceStat::calculate(const DataSample& sample) const {
    std::string key = unbiased_ ? "SampleVariance" : "PopulationVariance";
    if (auto cached = sample.GetCachedStat(key); cached.has_value()) {
        return *cached;
    }

    const std::vector<double>& data = sample.GetSelection();
    int n = static_cast<int>(data.size());
    if (unbiased_ && n < 2) {
        throw std::invalid_argument("Для исправленной дисперсии требуется минимум 2 элемента.");
    }
    if (!unbiased_ && n < 1) {
        throw std::invalid_argument("Выборка пуста.");
    }

    double sumSq = 0.0;
    if (auto cachedSumSq = sample.GetCachedStat("SumSqDev"); cachedSumSq.has_value()) {
        sumSq = *cachedSumSq;
    }
    else {
        double mean = MeanStat().calculate(sample);
        for (int i = 0; i < n; ++i) {
            double dx = data[i] - mean;
            sumSq += dx * dx;
        }
        sample.SetCachedStat("SumSqDev", sumSq);
    }

    double var = sumSq / (unbiased_ ? (n - 1) : n);
    sample.SetCachedStat(key, var);
    return var;
}

StdDevStat::StdDevStat(bool unbiased) : unbiased_(unbiased) {}

double StdDevStat::calculate(const DataSample& sample) const {
    std::string key = unbiased_ ? "SampleStdDev" : "PopulationStdDev";
    if (auto cached = sample.GetCachedStat(key); cached.has_value()) {
        return *cached;
    }

    double var = VarianceStat(unbiased_).calculate(sample);
    double sd = std::sqrt(var);
    sample.SetCachedStat(key, sd);
    return sd;
}

double SkewnessStat::calculate(const DataSample& sample) const {
    if (auto cached = sample.GetCachedStat("Skewness"); cached.has_value()) {
        return *cached;
    }

    const std::vector<double>& data = sample.GetSelection();
    int n = static_cast<int>(data.size());
    if (n < 3) {
        throw std::invalid_argument("Для коэффициента асимметрии требуется минимум 3 элемента.");
    }

    double popVar = VarianceStat(false).calculate(sample);
    if (popVar <= 0.0) {
        throw std::domain_error("Коэффициент асимметрии не определён: нулевая дисперсия выборки.");
    }

    double mean = MeanStat().calculate(sample);
    double sum3 = 0.0;
    for (int i = 0; i < n; ++i) {
        double dx = data[i] - mean;
        sum3 += dx * dx * dx;
    }

    double m3 = sum3 / n;
    double sigma = std::sqrt(popVar);
    double skew = m3 / (popVar * sigma);

    sample.SetCachedStat("Skewness", skew);
    return skew;
}

double KurtosisStat::calculate(const DataSample& sample) const {
    if (auto cached = sample.GetCachedStat("Kurtosis"); cached.has_value()) {
        return *cached;
    }

    const std::vector<double>& data = sample.GetSelection();
    int n = static_cast<int>(data.size());
    if (n < 4) {
        throw std::invalid_argument(
            "Для коэффициента эксцесса требуется минимум 4 элемента.");
    }

    double popVar = VarianceStat(false).calculate(sample);
    if (popVar <= 0.0) {
        throw std::domain_error(
            "Коэффициент эксцесса не определён: нулевая дисперсия выборки.");
    }

    double mean = MeanStat().calculate(sample);
    double sum4 = 0.0;
    for (int i = 0; i < n; ++i) {
        double dx = data[i] - mean;
        double dx2 = dx * dx;
        sum4 += dx2 * dx2;
    }

    double m4 = sum4 / n;
    double excessKurtosis = m4 / (popVar * popVar) - 3.0;

    sample.SetCachedStat("Kurtosis", excessKurtosis);
    return excessKurtosis;
}