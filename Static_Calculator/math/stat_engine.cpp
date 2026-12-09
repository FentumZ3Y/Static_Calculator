#include "stat_engine.h"

#include <stdexcept>
#include <utility>

#include "anova.h"
#include "correlation_stats.h"
#include "descriptive_stats.h"
#include "histogram.h"
#include "normality_tests.h"
#include "regressions_stats.h"



StatEngine::StatEngine(double alpha) : alpha_(alpha) {
    if (alpha <= 0.0 || alpha >= 1.0) {
        throw MathDomainException("Уровень значимости alpha должен лежать в интервале (0; 1).");
    }
    registerDefaultStrategies();
}



void StatEngine::registerDefaultStrategies() {
    registerUnivariate("Min", std::make_unique<MinStat>());
    registerUnivariate("Max", std::make_unique<MaxStat>());
    registerUnivariate("Range", std::make_unique<RangeStat>());
    registerUnivariate("Mean", std::make_unique<MeanStat>());
    registerUnivariate("Median", std::make_unique<MedianStat>());
    registerUnivariate("Mode", std::make_unique<ModeStat>());
    registerUnivariate("Q1", std::make_unique<QuartileStat>(1));
    registerUnivariate("Q2", std::make_unique<QuartileStat>(2));
    registerUnivariate("Q3", std::make_unique<QuartileStat>(3));
    registerUnivariate("IQR", std::make_unique<IqrStat>());
    registerUnivariate("SampleVariance", std::make_unique<VarianceStat>(true));
    registerUnivariate("PopulationVariance", std::make_unique<VarianceStat>(false));
    registerUnivariate("SampleStdDev", std::make_unique<StdDevStat>(true));
    registerUnivariate("PopulationStdDev", std::make_unique<StdDevStat>(false));
    registerUnivariate("Skewness", std::make_unique<SkewnessStat>());
    registerUnivariate("Kurtosis", std::make_unique<KurtosisStat>());

    registerBivariate("Pearson", std::make_unique<PearsonCorrelation>());
    registerBivariate("Spearman", std::make_unique<SpearmanCorrelation>());
    registerBivariate("Kendall", std::make_unique<KendallCorrelation>());

    registerRegression("Linear", std::make_unique<LinearRegression>());

    registerAlphaDependentTests();
}

void StatEngine::registerAlphaDependentTests() {
    registerNormalityTest("JarqueBera", std::make_unique<JarqueBeraTest>(alpha_));
    registerNormalityTest("PearsonChiSquare", std::make_unique<PearsonChiSquareTest>(alpha_));
    registerMultivariate("OneWayAnova", std::make_unique<Anova>(alpha_));
}



void StatEngine::registerUnivariate(
    const std::string& name,
    std::unique_ptr<IUnivariateStat> strategy) {
    if (name.empty() || !strategy) {
        throw std::invalid_argument("Некорректные аргументы регистрации одномерной стратегии.");
    }
    univariateStats_[name] = std::move(strategy);
}

void StatEngine::registerBivariate(
    const std::string& name,
    std::unique_ptr<IBivariateStat> strategy) {
    if (name.empty() || !strategy) {
        throw std::invalid_argument("Некорректные аргументы регистрации двухвыборочной стратегии.");
    }
    bivariateStats_[name] = std::move(strategy);
}

void StatEngine::registerRegression(
    const std::string& name,
    std::unique_ptr<IRegressionModel> model) {
    if (name.empty() || !model) {
        throw std::invalid_argument("Некорректные аргументы регистрации модели регрессии.");
    }
    regressionModels_[name] = std::move(model);
}

void StatEngine::registerNormalityTest(
    const std::string& name,
    std::unique_ptr<INormalityTest> test) {
    if (name.empty() || !test) {
        throw std::invalid_argument("Некорректные аргументы регистрации теста нормальности.");
    }
    normalityTests_[name] = std::move(test);
}

void StatEngine::registerMultivariate(
    const std::string& name,
    std::unique_ptr<IMultivariateStat> strategy) {
    if (name.empty() || !strategy) {
        throw std::invalid_argument("Некорректные аргументы регистрации многовыборочной стратегии.");
    }
    multivariateStats_[name] = std::move(strategy);
}



void StatEngine::setSignificanceLevel(double alpha) {
    if (alpha <= 0.0 || alpha >= 1.0) {
        throw MathDomainException("Уровень значимости alpha должен лежать в интервале (0; 1).");
    }
    alpha_ = alpha;
    registerAlphaDependentTests();
}

double StatEngine::getSignificanceLevel() const noexcept {
    return alpha_;
}



std::vector<std::string> StatEngine::getUnivariateNames() const {
    std::vector<std::string> names;
    names.reserve(univariateStats_.size());
    for (auto& [name, strategy] : univariateStats_) {
        names.push_back(name);
    }
    return names;
}

std::vector<std::string> StatEngine::getBivariateNames() const {
    std::vector<std::string> names;
    names.reserve(bivariateStats_.size());
    for (auto& [name, strategy] : bivariateStats_) {
        names.push_back(name);
    }
    return names;
}

std::vector<std::string> StatEngine::getRegressionNames() const {
    std::vector<std::string> names;
    names.reserve(regressionModels_.size());
    for (auto& [name, model] : regressionModels_) {
        names.push_back(name);
    }
    return names;
}

std::vector<std::string> StatEngine::getNormalityTestNames() const {
    std::vector<std::string> names;
    names.reserve(normalityTests_.size());
    for (auto& [name, test] : normalityTests_) {
        names.push_back(name);
    }
    return names;
}

std::vector<std::string> StatEngine::getMultivariateNames() const {
    std::vector<std::string> names;
    names.reserve(multivariateStats_.size());
    for (auto& [name, strategy] : multivariateStats_) {
        names.push_back(name);
    }
    return names;
}



double StatEngine::calculateUnivariate(
    const std::string& name,
    const DataSample& sample) const {
    auto it = univariateStats_.find(name);
    if (it == univariateStats_.end()) {
        throw std::out_of_range("Одномерная статистика не найдена: " + name);
    }

    double value = it->second->calculate(sample);
    return value;
}

std::map<std::string, double> StatEngine::calculateAllUnivariate(
    const DataSample& sample,
    std::map<std::string, std::string>* errors) const {
    std::map<std::string, double> results;
    if (errors) {
        errors->clear();
    }

    for (auto& [name, strategy] : univariateStats_) {
        try {
            double value = strategy->calculate(sample);
            results[name] = value;
        }
        catch (const MathDomainException& e) {
            if (errors) {
                (*errors)[name] = e.what();
            }
        }
    }

    return results;
}



HistogramResult StatEngine::buildHistogram(const DataSample& sample) const {
    return HistogramBuilder().build(sample);
}

NormalityTestResult StatEngine::calculateNormality(
    const std::string& name,
    const DataSample& sample) const {
    auto it = normalityTests_.find(name);
    if (it == normalityTests_.end()) {
        throw std::out_of_range("Тест на нормальность не найден: " + name);
    }
    return it->second->calculate(sample);
}

std::map<std::string, NormalityTestResult> StatEngine::calculateAllNormality(
    const DataSample& sample,
    std::map<std::string, std::string>* errors) const {
    std::map<std::string, NormalityTestResult> results;
    if (errors) {
        errors->clear();
    }

    for (auto& [name, test] : normalityTests_) {
        try {
            results[name] = test->calculate(sample);
        }
        catch (const MathDomainException& e) {
            if (errors) {
                (*errors)[name] = e.what();
            }
        }
    }

    return results;
}



double StatEngine::calculateBivariate(
    const std::string& name,
    const DataSample& sampleX,
    const DataSample& sampleY) const {
    auto it = bivariateStats_.find(name);
    if (it == bivariateStats_.end()) {
        throw std::out_of_range("Двухвыборочная статистика не найдена: " + name);
    }
    return it->second->calculate(sampleX, sampleY);
}

std::map<std::string, double> StatEngine::calculateAllBivariate(
    const DataSample& sampleX,
    const DataSample& sampleY,
    std::map<std::string, std::string>* errors) const {
    std::map<std::string, double> results;
    if (errors) {
        errors->clear();
    }

    for (auto& [name, strategy] : bivariateStats_) {
        try {
            results[name] = strategy->calculate(sampleX, sampleY);
        }
        catch (const MathDomainException& e) {
            if (errors) {
                (*errors)[name] = e.what();
            }
        }
    }

    return results;
}



RegressionResult StatEngine::calculateRegression(
    const std::string& name,
    const DataSample& sampleX,
    const DataSample& sampleY) const {
    auto it = regressionModels_.find(name);
    if (it == regressionModels_.end()) {
        throw std::out_of_range("Модель регрессии не найдена: " + name);
    }
    return it->second->calculate(sampleX, sampleY);
}



AnovaResult StatEngine::calculateMultivariate(
    const std::string& name,
    const std::vector<std::reference_wrapper<const DataSample>>& samples) const {
    auto it = multivariateStats_.find(name);
    if (it == multivariateStats_.end()) {
        throw std::out_of_range("Многовыборочный анализ не найден: " + name);
    }
    return it->second->calculate(samples);
}