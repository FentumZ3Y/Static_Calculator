#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "../core/data_sample.h"
#include "i_stat_strategy.h"

class StatEngine {
public:
    explicit StatEngine(double alpha = 0.05);
    ~StatEngine() = default;

    // Регистрация стратегий
    void registerUnivariate(const std::string& name, std::unique_ptr<IUnivariateStat> strategy);
    void registerBivariate(const std::string& name, std::unique_ptr<IBivariateStat> strategy);
    void registerRegression(const std::string& name, std::unique_ptr<IRegressionModel> model);
    void registerNormalityTest(const std::string& name, std::unique_ptr<INormalityTest> test);
    void registerMultivariate(const std::string& name, std::unique_ptr<IMultivariateStat> strategy);

    // Смена уровня значимости alpha для статистических критериев (нормальность и ANOVA)
    void setSignificanceLevel(double alpha);
    double getSignificanceLevel() const noexcept;

    // Списки зарегистрированных стратегий (чтобы контроллер не хардкодил имена)
    std::vector<std::string> getUnivariateNames() const;
    std::vector<std::string> getBivariateNames() const;
    std::vector<std::string> getRegressionNames() const;
    std::vector<std::string> getNormalityTestNames() const;
    std::vector<std::string> getMultivariateNames() const;

    // Одномерная статистика
    double calculateUnivariate(const std::string& name, const DataSample& sample) const;
    std::map<std::string, double> calculateAllUnivariate(
        const DataSample& sample,
        std::map<std::string, std::string>* errors = nullptr) const;

    // Гистограмма и тесты на нормальность
    HistogramResult buildHistogram(const DataSample& sample) const;
    NormalityTestResult calculateNormality(const std::string& name, const DataSample& sample) const;
    std::map<std::string, NormalityTestResult> calculateAllNormality(
        const DataSample& sample,
        std::map<std::string, std::string>* errors = nullptr) const;

    // Двухвыборочный анализ (корреляции и регрессия)
    double calculateBivariate(
        const std::string& name,
        const DataSample& sampleX,
        const DataSample& sampleY) const;
    std::map<std::string, double> calculateAllBivariate(
        const DataSample& sampleX,
        const DataSample& sampleY,
        std::map<std::string, std::string>* errors = nullptr) const;

    RegressionResult calculateRegression(
        const std::string& name,
        const DataSample& sampleX,
        const DataSample& sampleY) const;

    // Многовыборочный анализ (ANOVA)
    AnovaResult calculateMultivariate(
        const std::string& name,
        const std::vector<DataSample>& samples) const;

private:
    void registerDefaultStrategies();
    void registerAlphaDependentTests();

    double alpha_;

    std::map<std::string, std::unique_ptr<IUnivariateStat>> univariateStats_;
    std::map<std::string, std::unique_ptr<IBivariateStat>> bivariateStats_;
    std::map<std::string, std::unique_ptr<IRegressionModel>> regressionModels_;
    std::map<std::string, std::unique_ptr<INormalityTest>> normalityTests_;
    std::map<std::string, std::unique_ptr<IMultivariateStat>> multivariateStats_;
};