#pragma once

#include "../core/data_sample.h"
#include "i_stat_strategy.h"

// максимум
class MinStat : public IUnivariateStat {
public:
    double calculate(const DataSample& sample) const override;
};

//минимум
class MaxStat : public IUnivariateStat {
public:
    double calculate(const DataSample& sample) const override;
};

//размах
class RangeStat : public IUnivariateStat {
public:
    double calculate(const DataSample& sample) const override;
};

//среднее
class MeanStat : public IUnivariateStat {
public:
    double calculate(const DataSample& sample) const override;
};

//медиана
class MedianStat : public IUnivariateStat {
public:
    double calculate(const DataSample& sample) const override;
};

//мода
class ModeStat : public IUnivariateStat {
public:
    double calculate(const DataSample& sample) const override;
};

// квартиль
class QuartileStat : public IUnivariateStat {
public:
    explicit QuartileStat(int quartile);
    double calculate(const DataSample& sample) const override;

private:
    int quartile_;
};

// межквартильный размах
class IqrStat : public IUnivariateStat {
public:
    double calculate(const DataSample& sample) const override;
};

// дисперсия
class VarianceStat : public IUnivariateStat {
public:
    explicit VarianceStat(bool unbiased = true);
    double calculate(const DataSample& sample) const override;

private:
    bool unbiased_;
};

// стандартное отклонение
class StdDevStat : public IUnivariateStat {
public:
    explicit StdDevStat(bool unbiased = true);
    double calculate(const DataSample& sample) const override;

private:
    bool unbiased_;
};

// коэффициент асимметрии
class SkewnessStat : public IUnivariateStat {
public:
    double calculate(const DataSample& sample) const override;
};

// эксцесс
class KurtosisStat : public IUnivariateStat {
public:
    double calculate(const DataSample& sample) const override;
};