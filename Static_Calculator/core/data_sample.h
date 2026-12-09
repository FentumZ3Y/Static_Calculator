#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "exceptions.h"

class DataSample {
public:
    DataSample() = delete;
    explicit DataSample(std::vector<double> data, std::string name = "Sample");

    const std::vector<double>& GetSelection() const noexcept;
    const std::vector<double>& GetSortSelection() const;
    const std::string& GetName() const noexcept;
    size_t Size() const noexcept;

    void SetName(std::string newName);
    void ChangeElement(size_t index, double value);
    void AddElement(double value);

    std::optional<double> GetCachedStat(const std::string& key) const;
    void SetCachedStat(const std::string& key, double value) const;

private:
    void InvalidateCache() noexcept;

    std::string name;
    std::vector<double> selection;

    mutable std::vector<double> sortSelection;
    mutable std::map<std::string, double> uniStatistic;
};