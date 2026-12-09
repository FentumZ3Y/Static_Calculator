#include "data_sample.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

DataSample::DataSample(std::vector<double> data, std::string sampleName)
    : name(std::move(sampleName)), selection(std::move(data)) {
    if (selection.empty()) {
        throw DatasetException("Выборка не может быть пустой.");
    }
}



const std::vector<double>& DataSample::GetSelection() const noexcept {
    return selection;
}

const std::vector<double>& DataSample::GetSortSelection() const {
    if (sortSelection.empty()) {
        sortSelection = selection;
        std::sort(sortSelection.begin(), sortSelection.end());
    }
    return sortSelection;
}

const std::string& DataSample::GetName() const noexcept {
    return name;
}

int DataSample::Size() const noexcept {
    return static_cast<int>(selection.size());
}



void DataSample::SetName(std::string newName) {
    if (newName.empty()) {
        throw DatasetException("Имя выборки не может быть пустым.");
    }
    name = std::move(newName);
}

void DataSample::ChangeElement(int index, double value) {
    if (index >= selection.size()) {
        throw std::out_of_range("Индекс элемента выходит за пределы выборки.");
    }
    selection[index] = value;
    InvalidateCache();
}

void DataSample::AddElement(double value) {
    selection.push_back(value);
    InvalidateCache();
}

std::optional<double> DataSample::GetCachedStat(const std::string& key) const {
    auto it = uniStatistic.find(key);
    if (it != uniStatistic.end()) {
        return it->second;
    }
    return std::nullopt;
}

void DataSample::SetCachedStat(const std::string& key, double value) const {
    uniStatistic[key] = value;
}



void DataSample::InvalidateCache() noexcept {
    sortSelection.clear();
    uniStatistic.clear();
}