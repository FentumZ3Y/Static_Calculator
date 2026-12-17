#include "test_runner.h"

#include "../core/data_sample.h"
#include "../core/dataset_manager.h"
#include "../core/exceptions.h"
#include "../math/anova.h"
#include "../math/correlation_stats.h"
#include "../math/i_stat_strategy.h"
#include "../math/regressions_stats.h"
#include "../math/stat_engine.h"
#include "../math/stat_results.h"

#include <cmath>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

    // Кастомная стратегия для проверки принципа открытости/закрытости (OCP) в StatEngine.
    class CustomSumStat : public IUnivariateStat {
    public:
        double calculate(const DataSample& sample) const override {
            double sum = 0.0;
            for (double v : sample.GetSelection()) {
                sum += v;
            }
            return sum;
        }
    };

} // namespace

void runMathMultivariateTests(TestRunner& runner) {
    runner.beginSuite("БЛОК 3: КОРРЕЛЯЦИИ, РЕГРЕССИЯ, ANOVA И StatEngine (/math)");

    // --- Корреляции ---

    runner.runTest("PearsonCorrelation: эталоны (+1, -1, 0.9, 0.0) и кэш Mean/SumSqDev", []() {
        PearsonCorrelation pearson;

        DataSample x({ 1.0, 2.0, 3.0, 4.0, 5.0 }, "X");
        DataSample yPos({ 3.0, 5.0, 7.0, 9.0, 11.0 }, "Y_pos");
        DataSample yNeg({ 10.0, 8.0, 6.0, 4.0, 2.0 }, "Y_neg");
        DataSample yGen({ 2.0, 3.0, 5.0, 4.0, 6.0 }, "Y_gen");

        CHECK_NEAR(pearson.calculate(x, yPos), 1.0, TEST_EPSILON);
        CHECK_NEAR(pearson.calculate(x, yNeg), -1.0, TEST_EPSILON);
        CHECK_NEAR(pearson.calculate(x, yGen), 0.9, TEST_EPSILON);

        // Ортогональная пара (y = x^2 на симметричном X) -> r = 0
        DataSample xSym({ -2.0, -1.0, 0.0, 1.0, 2.0 }, "X_sym");
        DataSample ySq({ 4.0, 1.0, 0.0, 1.0, 4.0 }, "Y_sq");
        CHECK_NEAR(pearson.calculate(xSym, ySq), 0.0, TEST_EPSILON);

        CHECK_TRUE(x.GetCachedStat("Mean").has_value());
        CHECK_NEAR(*x.GetCachedStat("Mean"), 3.0, TEST_EPSILON);
        CHECK_TRUE(x.GetCachedStat("SumSqDev").has_value());
        CHECK_NEAR(*x.GetCachedStat("SumSqDev"), 10.0, TEST_EPSILON);
        });

    runner.runTest("SpearmanCorrelation: нелинейная монотонность и связки (ties)", []() {
        SpearmanCorrelation spearman;

        DataSample xMono({ 1.0, 2.0, 3.0, 4.0, 5.0 }, "X_mono");
        DataSample yInc({ 1.0, 4.0, 9.0, 16.0, 25.0 }, "Y_inc");
        DataSample yDec({ 100.0, 50.0, 10.0, 5.0, 1.0 }, "Y_dec");

        CHECK_NEAR(spearman.calculate(xMono, yInc), 1.0, TEST_EPSILON);
        CHECK_NEAR(spearman.calculate(xMono, yDec), -1.0, TEST_EPSILON);

        // Связки: ранги X = {1, 2.5, 2.5, 4}, ранги Y = {1, 2, 3, 4} -> rho = sqrt(0.9)
        DataSample xTies({ 10.0, 20.0, 20.0, 40.0 }, "X_ties");
        DataSample yLin({ 1.0, 2.0, 3.0, 4.0 }, "Y_lin");
        CHECK_NEAR(spearman.calculate(xTies, yLin), std::sqrt(0.9), TEST_EPSILON);
        });

    runner.runTest("KendallCorrelation (tau-b): без связок и со связками", []() {
        KendallCorrelation kendall;

        // C = 5, D = 1 -> tau = (5 - 1) / 6 = 2/3
        DataSample x1({ 1.0, 2.0, 3.0, 4.0 }, "X1");
        DataSample y1({ 1.0, 3.0, 2.0, 4.0 }, "Y1");
        CHECK_NEAR(kendall.calculate(x1, y1), 2.0 / 3.0, TEST_EPSILON);

        // C = 5, D = 0, T_x = 1, T_y = 0 -> tau_b = 5 / sqrt(6 * 5) = 5 / sqrt(30)
        DataSample xTies({ 10.0, 20.0, 20.0, 40.0 }, "X_ties");
        DataSample yLin({ 1.0, 2.0, 3.0, 4.0 }, "Y_lin");
        CHECK_NEAR(kendall.calculate(xTies, yLin), 5.0 / std::sqrt(30.0), TEST_EPSILON);
        });

    runner.runTest("Корреляции: разные длины, N < 2 и нулевая дисперсия", []() {
        PearsonCorrelation pearson;
        SpearmanCorrelation spearman;
        KendallCorrelation kendall;

        DataSample s3({ 1.0, 2.0, 3.0 }, "s3");
        DataSample s2({ 1.0, 2.0 }, "s2");
        DataSample s1a({ 1.0 }, "s1a");
        DataSample s1b({ 2.0 }, "s1b");
        DataSample c3({ 7.0, 7.0, 7.0 }, "c3");

        CHECK_THROWS(pearson.calculate(s3, s2), MathDomainException);
        CHECK_THROWS(spearman.calculate(s3, s2), MathDomainException);
        CHECK_THROWS(kendall.calculate(s3, s2), MathDomainException);

        CHECK_THROWS(pearson.calculate(s1a, s1b), MathDomainException);
        CHECK_THROWS(spearman.calculate(s1a, s1b), MathDomainException);
        CHECK_THROWS(kendall.calculate(s1a, s1b), MathDomainException);

        CHECK_THROWS(pearson.calculate(c3, s3), MathDomainException);
        CHECK_THROWS(pearson.calculate(s3, c3), MathDomainException);
        CHECK_THROWS(spearman.calculate(c3, s3), MathDomainException);
        CHECK_THROWS(spearman.calculate(s3, c3), MathDomainException);
        CHECK_THROWS(kendall.calculate(c3, s3), MathDomainException);
        CHECK_THROWS(kendall.calculate(s3, c3), MathDomainException);
        });

    // --- Парная линейная регрессия ---

    runner.runTest("LinearRegression: точная прямая, данные с шумом и константный Y", []() {
        LinearRegression reg;

        // Точная прямая: y = 2x + 3 -> a = 2, b = 3, R^2 = 1
        DataSample xExact({ 1.0, 2.0, 3.0, 4.0 }, "X_ex");
        DataSample yExact({ 5.0, 7.0, 9.0, 11.0 }, "Y_ex");
        RegressionResult rExact = reg.calculate(xExact, yExact);
        CHECK_EQ(static_cast<int>(rExact.coefficients.size()), 2);
        CHECK_NEAR(rExact.coefficients[1], 2.0, TEST_EPSILON);
        CHECK_NEAR(rExact.coefficients[0], 3.0, TEST_EPSILON);
        CHECK_NEAR(rExact.rSquared, 1.0, TEST_EPSILON);
        CHECK_FALSE(rExact.formula.empty());

        // Данные с шумом: S_xx = 10, S_yy = 10, S_xy = 9 -> a = 0.9, b = 1.3, R^2 = 0.81
        DataSample xNoisy({ 1.0, 2.0, 3.0, 4.0, 5.0 }, "X_n");
        DataSample yNoisy({ 2.0, 3.0, 5.0, 4.0, 6.0 }, "Y_n");
        RegressionResult rNoisy = reg.calculate(xNoisy, yNoisy);
        CHECK_NEAR(rNoisy.coefficients[1], 0.9, TEST_EPSILON);
        CHECK_NEAR(rNoisy.coefficients[0], 1.3, TEST_EPSILON);
        CHECK_NEAR(rNoisy.rSquared, 0.81, TEST_EPSILON);

        // Константный Y: a = 0, b = 7, R^2 = 1
        DataSample yConst({ 7.0, 7.0, 7.0, 7.0 }, "Y_const");
        RegressionResult rConst = reg.calculate(xExact, yConst);
        CHECK_NEAR(rConst.coefficients[1], 0.0, TEST_EPSILON);
        CHECK_NEAR(rConst.coefficients[0], 7.0, TEST_EPSILON);
        CHECK_NEAR(rConst.rSquared, 1.0, TEST_EPSILON);
        });

    runner.runTest("LinearRegression: разные длины, N < 2 и константный X", []() {
        LinearRegression reg;
        DataSample s3({ 1.0, 2.0, 3.0 }, "s3");
        DataSample s2({ 1.0, 2.0 }, "s2");
        DataSample s1({ 1.0 }, "s1");
        DataSample c3({ 5.0, 5.0, 5.0 }, "c3");

        CHECK_THROWS(reg.calculate(s3, s2), MathDomainException);
        CHECK_THROWS(reg.calculate(s1, s1), MathDomainException);
        CHECK_THROWS(reg.calculate(c3, s3), MathDomainException);
        });

    // --- Однофакторный дисперсионный анализ (ANOVA) ---

    runner.runTest("OneWayAnova: значимые различия (точное F = 27, p = 0.001)", []() {
        // df_B = 2, df_W = 6 -> p = (6 / (6 + 2 * 27))^3 = 0.1^3 = 0.001
        DataSample g1({ 1.0, 2.0, 3.0 }, "G1");
        DataSample g2({ 4.0, 5.0, 6.0 }, "G2");
        DataSample g3({ 7.0, 8.0, 9.0 }, "G3");

        OneWayAnova anova(0.05);
        AnovaResult res = anova.calculate({ g1, g2, g3 });

        CHECK_EQ(res.dfBetween, 2);
        CHECK_EQ(res.dfWithin, 6);
        CHECK_NEAR(res.fStat, 27.0, TEST_EPSILON);
        CHECK_NEAR(res.pValue, 0.001, 1e-7);
        CHECK_TRUE(res.isSignificant);
        });

    runner.runTest("OneWayAnova: незначимые различия (точное F = 0.75, p = 0.512)", []() {
        // df_B = 2, df_W = 6 -> p = (6 / (6 + 2 * 0.75))^3 = 0.8^3 = 0.512
        DataSample g1({ 1.0, 3.0, 5.0 }, "G1");
        DataSample g2({ 2.0, 4.0, 6.0 }, "G2");
        DataSample g3({ 3.0, 5.0, 7.0 }, "G3");

        OneWayAnova anova(0.05);
        AnovaResult res = anova.calculate({ g1, g2, g3 });

        CHECK_EQ(res.dfBetween, 2);
        CHECK_EQ(res.dfWithin, 6);
        CHECK_NEAR(res.fStat, 0.75, TEST_EPSILON);
        CHECK_NEAR(res.pValue, 0.512, 1e-7);
        CHECK_FALSE(res.isSignificant);
        });

    runner.runTest("OneWayAnova: вырожденный случай MS_W = 0 (MS_B = 0 и MS_B > 0)", []() {
        OneWayAnova anova(0.05);

        DataSample a1({ 5.0, 5.0 }, "A1");
        DataSample a2({ 5.0, 5.0 }, "A2");
        AnovaResult same = anova.calculate({ a1, a2 });
        CHECK_NEAR(same.fStat, 0.0, TEST_EPSILON);
        CHECK_NEAR(same.pValue, 1.0, TEST_EPSILON);
        CHECK_FALSE(same.isSignificant);

        DataSample b1({ 1.0, 1.0 }, "B1");
        DataSample b2({ 5.0, 5.0 }, "B2");
        AnovaResult diff = anova.calculate({ b1, b2 });
        CHECK_TRUE(std::isinf(diff.fStat) && diff.fStat > 0.0);
        CHECK_NEAR(diff.pValue, 0.0, TEST_EPSILON);
        CHECK_TRUE(diff.isSignificant);
        });

    runner.runTest("OneWayAnova: k < 2, N <= k (df_W = 0) и некорректное alpha", []() {
        OneWayAnova anova(0.05);
        DataSample g1({ 1.0, 2.0 }, "G1");
        DataSample s1({ 1.0 }, "S1");
        DataSample s2({ 2.0 }, "S2");
        DataSample s3({ 3.0 }, "S3");

        CHECK_THROWS(anova.calculate({}), MathDomainException);
        CHECK_THROWS(anova.calculate({ g1 }), MathDomainException);
        CHECK_THROWS(anova.calculate({ s1, s2, s3 }), MathDomainException);

        CHECK_THROWS(OneWayAnova(0.0), MathDomainException);
        CHECK_THROWS(OneWayAnova(1.0), MathDomainException);
        CHECK_THROWS(OneWayAnova(-0.1), MathDomainException);
        });

    // --- Фасад StatEngine ---

    runner.runTest("StatEngine: calculateAllUnivariate и изоляция ошибки ModeStat", []() {
        StatEngine engine(0.05);
        // Все элементы уникальны -> Mode должен попасть в errors, остальные метрики посчитаться
        DataSample sample({ 1.0, 2.0, 4.0, 8.0, 16.0 }, "unique5");

        std::map<std::string, std::string> errors;
        auto results = engine.calculateAllUnivariate(sample, &errors);

        CHECK_TRUE(results.count("Mean") == 1);
        CHECK_NEAR(results["Mean"], 6.2, TEST_EPSILON);
        CHECK_TRUE(results.count("Median") == 1);
        CHECK_NEAR(results["Median"], 4.0, TEST_EPSILON);
        CHECK_TRUE(results.count("Mode") == 0);
        CHECK_TRUE(errors.count("Mode") == 1);
        });

    runner.runTest("StatEngine: calculateAllBivariate и calculateAllNormality (изоляция ошибок)", []() {
        StatEngine engine(0.05);

        DataSample x({ 1.0, 2.0, 3.0, 4.0, 5.0 }, "X");
        DataSample y({ 2.0, 3.0, 5.0, 4.0, 6.0 }, "Y");
        std::map<std::string, std::string> corrErrors;
        auto corr = engine.calculateAllBivariate(x, y, &corrErrors);
        CHECK_TRUE(corrErrors.empty());
        CHECK_TRUE(corr.count("Pearson") == 1);
        CHECK_NEAR(corr["Pearson"], 0.9, TEST_EPSILON);
        CHECK_TRUE(corr.count("Spearman") == 1);
        CHECK_TRUE(corr.count("Kendall") == 1);

        // N = 10: JarqueBera (N >= 4) работает, PearsonChiSquare (N >= 30) уходит в errors
        DataSample small10({ 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0 }, "n10");
        std::map<std::string, std::string> normErrors;
        auto norm = engine.calculateAllNormality(small10, &normErrors);
        CHECK_EQ(static_cast<int>(norm.size()), 1);
        CHECK_EQ(static_cast<int>(normErrors.size()), 1);
        });

    runner.runTest("StatEngine: setSignificanceLevel обновляет порог alpha и валидирует его", []() {
        StatEngine engine(0.05);
        DataSample g1({ 1.0, 2.0, 3.0 }, "G1");
        DataSample g2({ 4.0, 5.0, 6.0 }, "G2");
        DataSample g3({ 7.0, 8.0, 9.0 }, "G3");

        // Точное p-value = 0.001
        AnovaResult r05 = engine.calculateMultivariate("OneWayAnova", { g1, g2, g3 });
        CHECK_TRUE(r05.isSignificant);

        engine.setSignificanceLevel(0.0005);
        AnovaResult r0005 = engine.calculateMultivariate("OneWayAnova", { g1, g2, g3 });
        CHECK_FALSE(r0005.isSignificant);

        CHECK_THROWS(engine.setSignificanceLevel(0.0), MathDomainException);
        CHECK_THROWS(engine.setSignificanceLevel(1.0), MathDomainException);
        CHECK_THROWS(StatEngine(1.5), MathDomainException);
        });

    runner.runTest("StatEngine + DatasetManager: интеграция getSamples (zero-copy) и регрессия", []() {
        DatasetManager manager;
        manager.addSample(DataSample({ 1.0, 2.0, 3.0 }, "G1"));
        manager.addSample(DataSample({ 4.0, 5.0, 6.0 }, "G2"));
        manager.addSample(DataSample({ 7.0, 8.0, 9.0 }, "G3"));

        StatEngine engine(0.05);
        auto groups = manager.getSamples({ "G1", "G2", "G3" });
        AnovaResult res = engine.calculateMultivariate("OneWayAnova", groups);
        CHECK_NEAR(res.fStat, 27.0, TEST_EPSILON);
        CHECK_NEAR(res.pValue, 0.001, 1e-7);

        RegressionResult reg = engine.calculateRegression(
            "Linear", manager.getSample("G1"), manager.getSample("G2"));
        CHECK_NEAR(reg.rSquared, 1.0, TEST_EPSILON);
        });

    runner.runTest("StatEngine: OCP (регистрация кастомной стратегии) и ошибки реестра", []() {
        StatEngine engine(0.05);
        DataSample sample({ 1.5, 2.5, 6.0 }, "S");

        engine.registerUnivariate("CustomSum", std::make_unique<CustomSumStat>());
        CHECK_NEAR(engine.calculateUnivariate("CustomSum", sample), 10.0, TEST_EPSILON);

        CHECK_THROWS(engine.registerUnivariate("", std::make_unique<CustomSumStat>()),
            std::invalid_argument);
        CHECK_THROWS(engine.registerUnivariate("NullStat", nullptr), std::invalid_argument);

        CHECK_THROWS(engine.calculateUnivariate("NoSuchStat", sample), std::out_of_range);
        CHECK_THROWS(engine.calculateBivariate("NoSuchCorr", sample, sample), std::out_of_range);
        CHECK_THROWS(engine.calculateRegression("NoSuchReg", sample, sample), std::out_of_range);
        CHECK_THROWS(engine.calculateMultivariate("NoSuchAnova", { sample, sample }),
            std::out_of_range);
        });
}