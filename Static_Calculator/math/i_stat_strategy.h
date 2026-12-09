#pragma once
#include "stat_results.h"
#include "../core/data_sample.h"
#include "../core/exceptions.h"

class IUnivariateStat {
public:
	virtual double calculate(const DataSample& sample) const = 0;
	IUnivariateStat();
	virtual ~IUnivariateStat();
};

class IBivariateStat {
public:
	virtual double calculate(const DataSample& s1, const DataSample& s2) const = 0;
	IBivariateStat();
	virtual ~IBivariateStat();
};

class IMultivariateStat {
public:
	virtual AnovaResult calculate(const std::vector<DataSample>& samples) const = 0;
	IMultivariateStat();
	virtual ~IMultivariateStat();
};

class IRegressionModel {
public:
	virtual RegressionResult calculate(const DataSample& sampleX, const DataSample& sampleY) const;
	IRegressionModel();
	virtual ~IRegressionModel();
};

class INormalityTest {
public:
	virtual ~INormalityTest() = default;

	virtual NormalityTestResult calculate(const DataSample& sample) const = 0;
};