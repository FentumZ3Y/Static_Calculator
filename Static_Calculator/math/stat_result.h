#pragma once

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