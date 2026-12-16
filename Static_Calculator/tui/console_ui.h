#pragma once

#include "../math/stat_results.h"

#include <map>
#include <string>
#include <vector>

struct SampleSummary {
    std::string name;
    int size = 0;
    bool isActive = false;
};

struct AppStatus {
    std::string activeSampleName;
    int activeSampleSize = 0;
    int totalSamples = 0;
    double alpha = 0.05;
};

class ConsoleUI {
public:
    ConsoleUI() = default;
    ~ConsoleUI() = default;

    // Настройка и управление экраном
    void initConsole() const;
    void clearScreen() const;
    void pause() const;

    // Заголовки и меню
    void showHeader(const std::string& title) const;
    void showMainMenu(const AppStatus& status) const;
    void showSubMenu(const std::string& title,
        const std::vector<std::string>& items) const;

    // Сообщения обратной связи
    void showInfo(const std::string& message) const;
    void showSuccess(const std::string& message) const;
    void showWarning(const std::string& message) const;
    void showError(const std::string& message) const;

    // Валидируемый ввод примитивов
    int readMenuChoice(int minChoice, int maxChoice) const;
    int readInt(const std::string& prompt, int minVal, int maxVal) const;
    double readDouble(const std::string& prompt) const;
    std::string readString(const std::string& prompt, bool allowEmpty = false) const;
    bool readYesNo(const std::string& prompt) const;

    // Специализированный ввод выборок и навигация по спискам
    std::vector<double> readDoubleVector(const std::string& prompt) const;
    int selectSample(const std::vector<SampleSummary>& samples,
        const std::string& prompt) const;
    std::vector<int> selectMultipleSamples(const std::vector<SampleSummary>& samples,
        int minCount,
        const std::string& prompt) const;

    // Просмотр выборок
    void displaySampleList(const std::vector<SampleSummary>& samples) const;
    void displaySampleValues(const std::string& sampleName,
        const std::vector<double>& values,
        int pageSize = 20) const;

    // Отображение результатов статистического анализа
    void displayUnivariateStats(const std::string& sampleName,
        int sampleSize,
        const std::map<std::string, double>& results,
        const std::map<std::string, std::string>& errors) const;
    void displayHistogram(const std::string& sampleName,
        const HistogramResult& histogram) const;
    void displayNormalityTests(const std::string& sampleName,
        int sampleSize,
        const std::map<std::string, NormalityTestResult>& results,
        const std::map<std::string, std::string>& errors) const;
    void displayBivariateStats(const std::string& nameX,
        const std::string& nameY,
        int sampleSize,
        const std::map<std::string, double>& results,
        const std::map<std::string, std::string>& errors) const;
    void displayRegression(const std::string& nameX,
        const std::string& nameY,
        const RegressionResult& regression) const;
    void displayAnova(const std::vector<std::string>& groupNames,
        const AnovaResult& anova,
        double alpha) const;

private:
    static constexpr int kLineWidth = 78;
    static constexpr int kMaxManualSampleSize = 1000000;

    static bool isUtf8Charset();
    static std::vector<std::string> splitIntoChars(const std::string& text);
    static int visibleLength(const std::string& text);
    static std::string trim(const std::string& text);
    static std::string padRight(const std::string& text, int width);
    static std::string padLeft(const std::string& text, int width);
    static std::string fitText(const std::string& text, int maxWidth);
    static std::vector<std::string> wrapText(const std::string& text, int maxWidth);
    static std::string formatDouble(double value, int precision = 4);
    static std::string formatPValue(double pValue);
    static bool parseIntToken(const std::string& token, int& outValue);
    static bool parseDoubleToken(const std::string& token, double& outValue);

    static std::string getUnivariateLabel(const std::string& key);
    static std::string getBivariateLabel(const std::string& key);
    static std::string getNormalityLabel(const std::string& key);

    static void printSeparator(char fill = '-', char corner = '+');
    static void printBoxLine(const std::string& text);
    static void printErrorNotes(const std::map<std::string, std::string>& errors,
        std::string(*labelResolver)(const std::string&));
};