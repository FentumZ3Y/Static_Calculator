#pragma once
#include <map>
#include<vector>
#include <string>

struct DataSample {
private:
	std::vector<double> selection;
	std::vector<double> sortSelection;
	std::map <std::string,  double> uniStatistic;
	void SetSortSelection();

public:
	DataSample() = delete;
	DataSample(std::vector<double> sel);

	std::vector<double> GetSelection();
	bool ChangeSelection(int ind, double value);
	std::vector<double> GetSortSelection();
	double GetUniStat(std::string& key);
	void SetUniStat(std::string& key, double value);
};