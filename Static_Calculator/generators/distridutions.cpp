#include "distributions.h"
#include "../core/exceptions.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

UniformGenerator::UniformGenerator(double minVal, double maxVal,
    std::optional<unsigned int> seed)
    : minVal_(minVal),
    maxVal_(maxVal),
    engine_(seed.has_value() ? *seed : std::random_device{}()) {
    if (!std::isfinite(minVal) || !std::isfinite(maxVal)) {
        throw MathDomainException("Границы равномерного распределения должны быть конечными числами.");
    }
    if (minVal >= maxVal) {
        throw MathDomainException("Нижняя граница равномерного распределения должна быть строго меньше верхней.");
    }
    if (!std::isfinite(maxVal - minVal)) {
        throw MathDomainException("Ширина диапазона превышает допустимый предел типа double.");
    }
}

DataSample UniformGenerator::generate(int count, const std::string& sampleName) {
    if (count <= 0) {
        throw MathDomainException("Объём выборки должен быть строго положительным.");
    }
    if (count > MAX_SAMPLE_SIZE) {
        throw MathDomainException("Объём выборки превышает максимально допустимый предел 1 000 000.");
    }

    std::uniform_real_distribution<double> dist(minVal_, maxVal_);
    std::vector<double> values;
    values.reserve(count);

    for (int i = 0; i < count; ++i) {
        values.push_back(dist(engine_));
    }

    return DataSample(std::move(values), sampleName);
}

NormalGenerator::NormalGenerator(double mean, double stdDev,
    std::optional<unsigned int> seed)
    : mean_(mean),
    stdDev_(stdDev),
    engine_(seed.has_value() ? *seed : std::random_device{}()) {
    if (!std::isfinite(mean) || !std::isfinite(stdDev)) {
        throw MathDomainException("Параметры нормального распределения должны быть конечными числами.");
    }
    if (stdDev <= 0.0) {
        throw MathDomainException("Стандартное отклонение должно быть строго положительным.");
    }
}

DataSample NormalGenerator::generate(int count, const std::string& sampleName) {
    if (count <= 0) {
        throw MathDomainException("Объём выборки должен быть строго положительным.");
    }
    if (count > MAX_SAMPLE_SIZE) {
        throw MathDomainException("Объём выборки превышает максимально допустимый предел.");
    }

    std::normal_distribution<double> dist(mean_, stdDev_);
    std::vector<double> values;
    values.reserve(count);

    for (int i = 0; i < count; ++i) {
        values.push_back(dist(engine_));
    }

    return DataSample(std::move(values), sampleName);
}

TruncatedNormalGenerator::TruncatedNormalGenerator(double mean, double stdDev,
    double minVal, double maxVal,
    std::optional<unsigned int> seed)
    : mean_(mean),
    stdDev_(stdDev),
    minVal_(minVal),
    maxVal_(maxVal),
    cdfAlpha_(0.0),
    cdfBeta_(0.0),
    reflected_(false),
    engine_(seed.has_value() ? *seed : std::random_device{}()) {
    if (!std::isfinite(mean) || !std::isfinite(stdDev) ||
        !std::isfinite(minVal) || !std::isfinite(maxVal)) {
        throw MathDomainException("Параметры усечённого нормального распределения должны быть конечными числами.");
    }
    if (stdDev <= 0.0) {
        throw MathDomainException("Стандартное отклонение должно быть строго положительным.");
    }
    if (minVal >= maxVal) {
        throw MathDomainException("Нижняя граница диапазона должна быть строго меньше верхней.");
    }

    double alpha = (minVal - mean) / stdDev;
    double beta = (maxVal - mean) / stdDev;
    if (!std::isfinite(alpha) || !std::isfinite(beta)) {
        throw MathDomainException("Стандартизованные границы диапазона выходят за пределы типа double.");
    }

    // Если весь интервал лежит в правом хвосте (alpha > 0), отражаем его в левый хвост,
    // где std::erfc сохраняет точность вплоть до вероятностей порядка 1e-308.
    if (alpha > 0.0) {
        reflected_ = true;
        cdfAlpha_ = normalCdf(-beta);
        cdfBeta_ = normalCdf(-alpha);
    }
    else {
        reflected_ = false;
        cdfAlpha_ = normalCdf(alpha);
        cdfBeta_ = normalCdf(beta);
    }

    if (cdfBeta_ <= cdfAlpha_ || cdfBeta_ < std::numeric_limits<double>::min()) {
        throw MathDomainException("Заданный диапазон [a, b] лежит слишком далеко в хвосте распределения (ближняя граница далее ~37.5*sigma от среднего) для точного расчёта в типе double.");
    }
}

DataSample TruncatedNormalGenerator::generate(int count, const std::string& sampleName) {
    if (count <= 0) {
        throw MathDomainException("Объём выборки должен быть строго положительным.");
    }
    if (count > MAX_SAMPLE_SIZE) {
        throw MathDomainException(
            "Объём выборки превышает максимально допустимый предел 1 000 000.");
    }

    std::uniform_real_distribution<double> dist(cdfAlpha_, cdfBeta_);
    std::vector<double> values;
    values.reserve(count);

    double effAlpha = reflected_ ? -(maxVal_ - mean_) / stdDev_ : (minVal_ - mean_) / stdDev_;
    double effBeta = reflected_ ? -(minVal_ - mean_) / stdDev_ : (maxVal_ - mean_) / stdDev_;

    for (int i = 0; i < count; ++i) {
        double u = dist(engine_);
        double z = 0.0;

        if (u <= 0.0) {
            z = effAlpha;
        }
        else if (u >= 1.0) {
            z = effBeta;
        }
        else {
            z = inverseNormalCdf(u);
        }

        if (reflected_) {
            z = -z;
        }

        double x = mean_ + stdDev_ * z;
        values.push_back(std::clamp(x, minVal_, maxVal_));
    }

    return DataSample(std::move(values), sampleName);
}

double TruncatedNormalGenerator::normalCdf(double z) {
    return 0.5 * std::erfc(-z / std::sqrt(2.0));
}

double TruncatedNormalGenerator::inverseNormalCdf(double p) {
    // Рациональная аппроксимация Питера Аклама (относительная ошибка < 1.15e-9)
    static constexpr double a1 = -3.969683028665376e+01;
    static constexpr double a2 = 2.209460984245205e+02;
    static constexpr double a3 = -2.759285104469687e+02;
    static constexpr double a4 = 1.383577518672690e+02;
    static constexpr double a5 = -3.066479806614716e+01;
    static constexpr double a6 = 2.506628277459239e+00;

    static constexpr double b1 = -5.447609879822406e+01;
    static constexpr double b2 = 1.615858368580409e+02;
    static constexpr double b3 = -1.556989798598866e+02;
    static constexpr double b4 = 6.680131188771972e+01;
    static constexpr double b5 = -1.328068155288572e+01;

    static constexpr double c1 = -7.784894002430293e-03;
    static constexpr double c2 = -3.223964580411365e-01;
    static constexpr double c3 = -2.400758277161838e+00;
    static constexpr double c4 = -2.549732539343734e+00;
    static constexpr double c5 = 4.374664141464968e+00;
    static constexpr double c6 = 2.938163982698783e+00;

    static constexpr double d1 = 7.784695709041462e-03;
    static constexpr double d2 = 3.224671290700398e-01;
    static constexpr double d3 = 2.445134137142996e+00;
    static constexpr double d4 = 3.754408661907416e+00;

    static constexpr double pLow = 0.02425;
    static constexpr double pHigh = 1.0 - pLow;

    if (p < pLow) {
        double q = std::sqrt(-2.0 * std::log(p));
        return (((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6) /
            ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
    }

    if (p <= pHigh) {
        double q = p - 0.5;
        double r = q * q;
        return (((((a1 * r + a2) * r + a3) * r + a4) * r + a5) * r + a6) * q /
            (((((b1 * r + b2) * r + b3) * r + b4) * r + b5) * r + 1.0);
    }

    double q = std::sqrt(-2.0 * std::log(1.0 - p));
    return -(((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6) /
        ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
}