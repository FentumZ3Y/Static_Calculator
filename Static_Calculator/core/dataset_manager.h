#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "data_sample.h"

class DatasetManager {
public:
    DatasetManager() = default;

    void addSample(DataSample sample, bool overwrite = false);
    void removeSample(const std::string& name);
    void renameSample(const std::string& oldName, const std::string& newName);
    void clear();

    bool hasSample(const std::string& name) const;
    bool empty() const;
    int count() const;
    std::vector<std::string> getSampleNames() const;

    const DataSample& getSample(const std::string& name) const;
    DataSample& getSample(const std::string& name);
    std::vector<std::reference_wrapper<const DataSample>> getSamples(const std::vector<std::string>& names) const;

    void setActiveSample(const std::string& name);
    bool hasActiveSample() const;
    std::optional<std::string> getActiveSampleName() const;
    const DataSample& getActiveSample() const;
    DataSample& getActiveSample();

private:
    static bool isBlank(const std::string& text);

    std::map<std::string, DataSample> samples_;
    std::optional<std::string> activeSampleName_;
};