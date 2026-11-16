#pragma once
#include "i_stat_strategy.h"
#include <vector>
#include "..\core\data_sample.h"

class Anova : IMultivariateStat {
	Anova();
	~Anova();
	AnovaResult calculate(const std::vector<DataSample>& samples) const = 0;
};

struct AnovaResult {
	double FStat;
	double pValue;
	bool isImportant;
};