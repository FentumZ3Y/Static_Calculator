#pragma once

double TINY = 10e-30;
double EPSILON = 10e-10;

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