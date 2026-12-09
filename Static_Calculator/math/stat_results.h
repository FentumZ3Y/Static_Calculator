#pragma once

#include <vector>
#include <string>

struct AnovaResult {
    double fStat = 0.0;
    double pValue = 1.0;
    int dfBetween = 0;
    int dfWithin = 0;
    bool isSignificant = false;
};


struct RegressionResult {
    std::vector<double> coefficients;
    double rSquared = 0.0;
    std::string formula;
};

struct HistogramBin {
    double lowerBound = 0.0;
    double upperBound = 0.0;
    int count = 0;
    double relativeFrequency = 0.0;
};

struct HistogramResult {
    std::vector<HistogramBin> bins;
    double binWidth = 0.0;
    int totalCount = 0;
};

struct NormalityTestResult {
    std::string testName;
    double statistic = 0.0;
    double pValue = 0.0;
    double alpha = 0.05;
    int degreesOfFreedom = 0;
    bool isNormal = false;
};