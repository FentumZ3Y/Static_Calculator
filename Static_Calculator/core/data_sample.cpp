#include <map>
#include <string>
#include <vector>
#include<algorithm>
#include "data_sample.h"

void DataSample::SetSortSelection() {
	sortSelection = selection; //переделать на нормальное копирование
	std::sort(selection.begin(), selection.end());
};

DataSample::DataSample(std::vector<double> selection) : selection(selection){
	SetSortSelection();
};

std::vector<double> DataSample::GetSelection() {
	return selection;
};

bool DataSample::ChangeSelection(int ind, double value) {
	try {
		selection[ind] = value;
		SetSortSelection();
		uniStatistic.clear();
		return true;
	}
	catch(...) {
		return false;
	}
};

std::vector<double> DataSample::GetSortSelection() {
	return sortSelection;
};

double DataSample::GetUniStat(std::string& key) {
	if(uniStatistic.contains(key))
		return uniStatistic[key];
	
	return NULL;
}

void DataSample::SetUniStat(std::string& key, double value) {
	uniStatistic[key] = value;
}