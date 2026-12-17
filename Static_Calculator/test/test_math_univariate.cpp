#include "test_runner.h"

#include "../core/data_sample.h"
#include "../core/exceptions.h"
#include "../math/descriptive_stats.h"
#include "../math/histogram.h"
#include "../math/normality_tests.h"
#include "../math/stat_results.h"

#include <cmath>
#include <vector>

namespace {

    // Детерминированная выборка квантилей N(0, 1) (формула Абрамовица — Стегуна 26.2.23)
    // Гарантированно симметрична и воспроизводима на любом компиляторе.
    std::vector<double> makeDeterministicNormalSample(int halfCount) {
        const int n = halfCount * 2;
        std::vector<double> data;
        data.reserve(static_cast<std::size_t>(n));

        for (int i = 0; i < halfCount; ++i) {
            const double p = (static_cast<double>(i) + 0.5) / static_cast<double>(n);
            const double t = std::sqrt(-2.0 * std::log(p));
            const double num = 2.515517 + 0.802853 * t + 0.010328 * t * t;
            const double den = 1.0 + 1.432788 * t + 0.189269 * t * t + 0.001308 * t * t * t;
            const double z = t - num / den;
            data.push_back(-z);
            data.push_back(z);
        }
        return data;
    }

    // Явно ненормальная (двумодальная) выборка с достаточным разбросом для всех бинов.
    std::vector<double> makeBimodalSample() {
        std::vector<double> data;
        data.reserve(200);
        for (int i = 0; i < 100; ++i) {
            data.push_back(2.0 * static_cast<double>(i) / 99.0);
            data.push_back(8.0 + 2.0 * static_cast<double>(i) / 99.0);
        }
        return data;
    }

} // namespace

void runMathUnivariateTests(TestRunner& runner) {
    runner.beginSuite("БЛОК 2: ОДНОМЕРНАЯ МАТЕМАТИКА (/math)");

    // --- Базовые описательные характеристики ---

    runner.runTest("Min, Max, Range, Mean, Median, Mode: эталонный расчёт", []() {
        DataSample sample({ 4.0, 2.0, 9.0, 2.0, 8.0 }, "basic");

        CHECK_NEAR(MinStat().calculate(sample), 2.0, TEST_EPSILON);
        CHECK_NEAR(MaxStat().calculate(sample), 9.0, TEST_EPSILON);
        CHECK_NEAR(RangeStat().calculate(sample), 7.0, TEST_EPSILON);
        CHECK_NEAR(MeanStat().calculate(sample), 5.0, TEST_EPSILON);
        CHECK_NEAR(MedianStat().calculate(sample), 4.0, TEST_EPSILON);
        CHECK_NEAR(ModeStat().calculate(sample), 2.0, TEST_EPSILON);
        });

    runner.runTest("VarianceStat и StdDevStat: смещённая (N) и исправленная (N-1)", []() {
        // Среднее = 5.0; отклонения: -1, -3, +4, -3, +3; сумма квадратов = 44.0
        DataSample sample({ 4.0, 2.0, 9.0, 2.0, 8.0 }, "var_test");

        CHECK_NEAR(VarianceStat(false).calculate(sample), 8.8, TEST_EPSILON);
        CHECK_NEAR(VarianceStat(true).calculate(sample), 11.0, TEST_EPSILON);
        CHECK_NEAR(StdDevStat(false).calculate(sample), std::sqrt(8.8), TEST_EPSILON);
        CHECK_NEAR(StdDevStat(true).calculate(sample), std::sqrt(11.0), TEST_EPSILON);

        auto cachedSumSq = sample.GetCachedStat("SumSqDev");
        CHECK_TRUE(cachedSumSq.has_value());
        CHECK_NEAR(*cachedSumSq, 44.0, TEST_EPSILON);
        });

    runner.runTest("QuartileStat (R-7) и IqrStat: чётный и нечётный объёмы", []() {
        DataSample evenSample({ 60.0, 10.0, 40.0, 20.0, 50.0, 30.0 }, "even");
        CHECK_NEAR(QuartileStat(1).calculate(evenSample), 22.5, TEST_EPSILON);
        CHECK_NEAR(QuartileStat(2).calculate(evenSample), 35.0, TEST_EPSILON);
        CHECK_NEAR(QuartileStat(3).calculate(evenSample), 47.5, TEST_EPSILON);
        CHECK_NEAR(MedianStat().calculate(evenSample), 35.0, TEST_EPSILON);
        CHECK_NEAR(IqrStat().calculate(evenSample), 25.0, TEST_EPSILON);

        DataSample oddSample({ 16.0, 1.0, 8.0, 2.0, 4.0 }, "odd");
        CHECK_NEAR(QuartileStat(1).calculate(oddSample), 2.0, TEST_EPSILON);
        CHECK_NEAR(QuartileStat(2).calculate(oddSample), 4.0, TEST_EPSILON);
        CHECK_NEAR(QuartileStat(3).calculate(oddSample), 8.0, TEST_EPSILON);
        CHECK_NEAR(IqrStat().calculate(oddSample), 6.0, TEST_EPSILON);
        });

    runner.runTest("Краевой случай N = 1: допустимые метрики и запрет N - 1", []() {
        DataSample single({ 42.0 }, "single");

        CHECK_NEAR(MinStat().calculate(single), 42.0, TEST_EPSILON);
        CHECK_NEAR(MaxStat().calculate(single), 42.0, TEST_EPSILON);
        CHECK_NEAR(RangeStat().calculate(single), 0.0, TEST_EPSILON);
        CHECK_NEAR(MeanStat().calculate(single), 42.0, TEST_EPSILON);
        CHECK_NEAR(MedianStat().calculate(single), 42.0, TEST_EPSILON);
        CHECK_NEAR(ModeStat().calculate(single), 42.0, TEST_EPSILON);
        CHECK_NEAR(QuartileStat(1).calculate(single), 42.0, TEST_EPSILON);
        CHECK_NEAR(QuartileStat(3).calculate(single), 42.0, TEST_EPSILON);
        CHECK_NEAR(IqrStat().calculate(single), 0.0, TEST_EPSILON);
        CHECK_NEAR(VarianceStat(false).calculate(single), 0.0, TEST_EPSILON);
        CHECK_NEAR(StdDevStat(false).calculate(single), 0.0, TEST_EPSILON);

        CHECK_THROWS(VarianceStat(true).calculate(single), MathDomainException);
        CHECK_THROWS(StdDevStat(true).calculate(single), MathDomainException);
        });

    runner.runTest("ModeStat: отсутствие повторений при N > 1 вызывает MathDomainException", []() {
        DataSample uniqueSample({ 1.1, 2.2, 3.3, 4.4 }, "unique");
        CHECK_THROWS(ModeStat().calculate(uniqueSample), MathDomainException);
        });

    runner.runTest("QuartileStat: некорректный номер квартиля вызывает исключение", []() {
        CHECK_THROWS_ANY(QuartileStat(0));
        CHECK_THROWS_ANY(QuartileStat(4));
        CHECK_THROWS_ANY(QuartileStat(-1));
        });

    // --- Асимметрия и эксцесс ---

    runner.runTest("SkewnessStat и KurtosisStat: симметричная и асимметричная выборки", []() {
        // Симметричная: {-2, -1, 0, 1, 2} -> m2 = 2, m3 = 0, m4 = 6.8
        // Skewness = 0, Excess Kurtosis = 6.8 / 4 - 3 = -1.3
        DataSample sym({ -2.0, -1.0, 0.0, 1.0, 2.0 }, "sym");
        CHECK_NEAR(SkewnessStat().calculate(sym), 0.0, TEST_EPSILON);
        CHECK_NEAR(KurtosisStat().calculate(sym), -1.3, TEST_EPSILON);

        // Асимметричная: {1, 1, 1, 5} -> mean = 2, m2 = 3, m3 = 6, m4 = 21
        // Skewness = 6 / (3*sqrt(3)) = 2/sqrt(3), Excess Kurtosis = 21/9 - 3 = -2/3
        DataSample asym({ 1.0, 1.0, 1.0, 5.0 }, "asym");
        CHECK_NEAR(SkewnessStat().calculate(asym), 2.0 / std::sqrt(3.0), TEST_EPSILON);
        CHECK_NEAR(KurtosisStat().calculate(asym), -2.0 / 3.0, TEST_EPSILON);
        });

    runner.runTest("SkewnessStat и KurtosisStat: малый объём и нулевая дисперсия", []() {
        DataSample two({ 1.0, 2.0 }, "n2");
        DataSample three({ 1.0, 2.0, 4.0 }, "n3");
        DataSample constant({ 5.0, 5.0, 5.0, 5.0 }, "const");

        CHECK_THROWS(SkewnessStat().calculate(two), MathDomainException);
        CHECK_THROWS(SkewnessStat().calculate(constant), MathDomainException);

        CHECK_THROWS(KurtosisStat().calculate(three), MathDomainException);
        CHECK_THROWS(KurtosisStat().calculate(constant), MathDomainException);
        });

    // --- Гистограмма (формула Стёрджеса) ---

    runner.runTest("HistogramBuilder: формула Стёрджеса, частоты и попадание x_max в последний бин", []() {
        // N = 8 -> k = 1 + floor(log2(8)) = 4 интервала шириной 7 / 4 = 1.75
        // По 2 элемента в каждом интервале, x_max = 7.0 должен попасть в 4-й бин
        DataSample sample({ 0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0 }, "hist8");
        HistogramBuilder builder;
        HistogramResult hist = builder.build(sample);

        CHECK_EQ(static_cast<int>(hist.bins.size()), 4);
        CHECK_NEAR(hist.binWidth, 1.75, TEST_EPSILON);
        CHECK_NEAR(hist.bins.front().lowerBound, 0.0, TEST_EPSILON);
        CHECK_NEAR(hist.bins.back().upperBound, 7.0, TEST_EPSILON);

        int sumCounts = 0;
        double sumFreqs = 0.0;
        for (const auto& bin : hist.bins) {
            CHECK_EQ(bin.count, 2);
            CHECK_NEAR(bin.relativeFrequency, 0.25, TEST_EPSILON);
            sumCounts += bin.count;
            sumFreqs += bin.relativeFrequency;
        }
        CHECK_EQ(sumCounts, 8);
        CHECK_NEAR(sumFreqs, 1.0, TEST_EPSILON);
        });

    runner.runTest("HistogramBuilder: N < 2 и константная выборка вызывают MathDomainException", []() {
        HistogramBuilder builder;
        DataSample single({ 3.0 }, "n1");
        DataSample constant({ 3.0, 3.0, 3.0, 3.0 }, "const");

        CHECK_THROWS(builder.build(single), MathDomainException);
        CHECK_THROWS(builder.build(constant), MathDomainException);
        });

    // --- Критерий Харке — Бера ---

    runner.runTest("JarqueBeraTest: точная формула JB, p-value и заполнение кэша", []() {
        // Для {1, 1, 1, 5}: S^2 = 4/3, K^2 = 4/9 -> JB = (4/6)*(4/3 + 1/9) = 26/27
        DataSample sample({ 1.0, 1.0, 1.0, 5.0 }, "jb_exact");
        JarqueBeraTest test(0.05);
        NormalityTestResult res = test.calculate(sample);

        const double expectedJb = 26.0 / 27.0;
        const double expectedP = std::exp(-expectedJb / 2.0);

        CHECK_EQ(res.degreesOfFreedom, 2);
        CHECK_NEAR(res.alpha, 0.05, TEST_EPSILON);
        CHECK_NEAR(res.statistic, expectedJb, TEST_EPSILON);
        CHECK_NEAR(res.pValue, expectedP, TEST_EPSILON);
        CHECK_TRUE(res.isNormal);

        CHECK_TRUE(sample.GetCachedStat("Skewness").has_value());
        CHECK_TRUE(sample.GetCachedStat("Kurtosis").has_value());
        });

    runner.runTest("JarqueBeraTest: нормальная выборка принимается, двумодальная отвергается", []() {
        DataSample normalSample(makeDeterministicNormalSample(50), "normal_100");
        DataSample bimodalSample(makeBimodalSample(), "bimodal_200");

        JarqueBeraTest test(0.05);

        NormalityTestResult normRes = test.calculate(normalSample);
        CHECK_TRUE(normRes.isNormal);
        CHECK_TRUE(normRes.pValue >= 0.05);

        NormalityTestResult bimodRes = test.calculate(bimodalSample);
        CHECK_FALSE(bimodRes.isNormal);
        CHECK_TRUE(bimodRes.pValue < 0.01);
        });

    runner.runTest("JarqueBeraTest: ошибки на N < 4, константе и некорректном alpha", []() {
        JarqueBeraTest test(0.05);
        DataSample small({ 1.0, 2.0, 3.0 }, "n3");
        DataSample constant({ 2.0, 2.0, 2.0, 2.0 }, "const");

        CHECK_THROWS(test.calculate(small), MathDomainException);
        CHECK_THROWS(test.calculate(constant), MathDomainException);
        CHECK_THROWS_ANY(JarqueBeraTest(0.0));
        CHECK_THROWS_ANY(JarqueBeraTest(1.0));
        CHECK_THROWS_ANY(JarqueBeraTest(-0.05));
        });

    // --- Критерий хи-квадрат Пирсона ---

    runner.runTest("PearsonChiSquareTest: нормальная выборка не отвергает H0", []() {
        DataSample normalSample(makeDeterministicNormalSample(50), "normal_100");
        PearsonChiSquareTest test(0.05);
        NormalityTestResult res = test.calculate(normalSample);

        CHECK_TRUE(res.degreesOfFreedom >= 1);
        CHECK_TRUE(res.statistic >= 0.0);
        CHECK_TRUE(res.pValue >= 0.05 && res.pValue <= 1.0);
        CHECK_NEAR(res.alpha, 0.05, TEST_EPSILON);
        CHECK_TRUE(res.isNormal);
        });

    runner.runTest("PearsonChiSquareTest: двумодальная выборка уверенно отвергает H0", []() {
        DataSample bimodalSample(makeBimodalSample(), "bimodal_200");
        PearsonChiSquareTest test(0.05);
        NormalityTestResult res = test.calculate(bimodalSample);

        CHECK_TRUE(res.degreesOfFreedom >= 1);
        CHECK_TRUE(res.statistic > 50.0);
        CHECK_TRUE(res.pValue >= 0.0 && res.pValue < 1e-6);
        CHECK_FALSE(res.isNormal);
        });

    runner.runTest("PearsonChiSquareTest: ограничения N < 30, константа, m < 4 и alpha", []() {
        PearsonChiSquareTest test(0.05);

        std::vector<double> data29;
        for (int i = 0; i < 29; ++i) {
            data29.push_back(static_cast<double>(i));
        }
        DataSample small29(data29, "n29");

        DataSample constant(std::vector<double>(40, 3.14), "const40");

        // N = 30, но один гигантский выброс схлопывает почти все бины при объединении E_j >= 5 -> m < 4
        std::vector<double> degenerate(30, 0.0);
        degenerate.back() = 1000.0;
        DataSample collapsed(degenerate, "collapsed");

        CHECK_THROWS(test.calculate(small29), MathDomainException);
        CHECK_THROWS(test.calculate(constant), MathDomainException);
        CHECK_THROWS(test.calculate(collapsed), MathDomainException);
        CHECK_THROWS_ANY(PearsonChiSquareTest(0.0));
        CHECK_THROWS_ANY(PearsonChiSquareTest(1.0));
        });
}