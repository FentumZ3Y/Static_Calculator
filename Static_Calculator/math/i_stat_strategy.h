#pragma once
#include "stat_results.h"
#include "../core/data_sample.h"
#include "../core/exceptions.h"
#include <functional>

class IUnivariateStat {
public:
	virtual double calculate(const DataSample& sample) const = 0;
	IUnivariateStat() = default;
	virtual ~IUnivariateStat() = default;
};

class IBivariateStat {
public:
	virtual double calculate(const DataSample& s1, const DataSample& s2) const = 0;
	IBivariateStat() = default;
	virtual ~IBivariateStat() = default;
};

class IMultivariateStat {
public:
	virtual ~IMultivariateStat() = default;
	IMultivariateStat() = default;
	virtual AnovaResult calculate(const std::vector<std::reference_wrapper<const DataSample>>& samples) const = 0;
};

class IRegressionModel {
public:
	virtual RegressionResult calculate(const DataSample& sampleX, const DataSample& sampleY) const = 0;
	IRegressionModel() = default;
	virtual ~IRegressionModel() = default;
};

class INormalityTest {
public:
	virtual ~INormalityTest() = default;
	INormalityTest() = default;
	virtual NormalityTestResult calculate(const DataSample& sample) const = 0;
};