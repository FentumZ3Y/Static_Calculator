#include "dataset_manager.h"
#include "exceptions.h"

#include <algorithm>
#include <cctype>
#include <utility>

bool DatasetManager::isBlank(const std::string& text) {
    return std::all_of(text.begin(), text.end(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
        });
}

void DatasetManager::addSample(DataSample sample, bool overwrite) {
    std::string name = sample.GetName();
    if (isBlank(name)) {
        throw DatasetException("Имя выборки не может быть пустым.");
    }

    auto it = samples_.find(name);
    if (it != samples_.end()) {
        if (!overwrite) {
            throw DatasetException("Выборка с именем \"" + name + "\" уже существует.");
        }
        samples_.erase(it);
    }

    samples_.emplace(name, std::move(sample));

    if (!activeSampleName_.has_value()) {
        activeSampleName_ = name;
    }
}

void DatasetManager::removeSample(const std::string& name) {
    auto it = samples_.find(name);
    if (it == samples_.end()) {
        throw DatasetException("Выборка \"" + name + "\" не найдена.");
    }

    samples_.erase(it);

    if (activeSampleName_.has_value() && *activeSampleName_ == name) {
        if (samples_.empty()) {
            activeSampleName_.reset();
        }
        else {
            activeSampleName_ = samples_.begin()->first;
        }
    }
}

void DatasetManager::renameSample(const std::string& oldName, const std::string& newName) {
    if (isBlank(newName)) {
        throw DatasetException("Новое имя выборки не может быть пустым.");
    }

    auto it = samples_.find(oldName);
    if (it == samples_.end()) {
        throw DatasetException("Выборка \"" + oldName + "\" не найдена.");
    }

    if (oldName == newName) {
        return;
    }

    if (samples_.find(newName) != samples_.end()) {
        throw DatasetException("Выборка с именем \"" + newName + "\" уже существует.");
    }

    auto node = samples_.extract(it);
    node.key() = newName;
    node.mapped().SetName(newName);
    samples_.insert(std::move(node));

    if (activeSampleName_.has_value() && *activeSampleName_ == oldName) {
        activeSampleName_ = newName;
    }
}

void DatasetManager::clear() {
    samples_.clear();
    activeSampleName_.reset();
}

bool DatasetManager::hasSample(const std::string& name) const {
    return samples_.find(name) != samples_.end();
}

bool DatasetManager::empty() const {
    return samples_.empty();
}

int DatasetManager::count() const {
    return static_cast<int>(samples_.size());
}

std::vector<std::string> DatasetManager::getSampleNames() const {
    std::vector<std::string> names;
    names.reserve(samples_.size());
    for (const auto& entry : samples_) {
        names.push_back(entry.first);
    }
    return names;
}

const DataSample& DatasetManager::getSample(const std::string& name) const {
    auto it = samples_.find(name);
    if (it == samples_.end()) {
        throw DatasetException("Выборка \"" + name + "\" не найдена.");
    }
    return it->second;
}

DataSample& DatasetManager::getSample(const std::string& name) {
    auto it = samples_.find(name);
    if (it == samples_.end()) {
        throw DatasetException("Выборка \"" + name + "\" не найдена.");
    }
    return it->second;
}

std::vector<std::reference_wrapper<const DataSample>> DatasetManager::getSamples(
    const std::vector<std::string>& names) const {
    std::vector<std::reference_wrapper<const DataSample>> result;
    result.reserve(names.size());
    for (const std::string& name : names) {
        result.push_back(std::cref(getSample(name)));
    }
    return result;
}

void DatasetManager::setActiveSample(const std::string& name) {
    if (!hasSample(name)) {
        throw DatasetException(
            "Невозможно сделать активной несуществующую выборку \"" + name + "\".");
    }
    activeSampleName_ = name;
}

bool DatasetManager::hasActiveSample() const {
    return activeSampleName_.has_value();
}

std::optional<std::string> DatasetManager::getActiveSampleName() const {
    return activeSampleName_;
}

const DataSample& DatasetManager::getActiveSample() const {
    if (!activeSampleName_.has_value()) {
        throw DatasetException("Активная выборка не выбрана.");
    }
    return getSample(*activeSampleName_);
}

DataSample& DatasetManager::getActiveSample() {
    if (!activeSampleName_.has_value()) {
        throw DatasetException("Активная выборка не выбрана.");
    }
    return getSample(*activeSampleName_);
}