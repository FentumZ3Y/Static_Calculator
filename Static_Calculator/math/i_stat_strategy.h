#pragma once

class IUnivariateStat {
	virtual double calculate(const DataSample& sample) const = 0;
	IUnivariateStat();
	virtual ~IUnivariateStat();
};

class IBivariateStat {
	virtual double calculate(const DataSample& s1, const DataSample& s2) const = 0;
	IBivariateStat();
	virtual ~IBivariateStat();
};

class IMultivariateStat {
	virtual AnovaResult calculate(const std::vector<DataSample>& samples) const = 0;
	IMultivariateStat();
	virtual ~IMultivariateStat();
};