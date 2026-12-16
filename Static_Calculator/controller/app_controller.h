#pragma once

#include "../core/dataset_manager.h"
#include "../core/exceptions.h"
#include "../io/csv_file_handler.h"
#include "../io/i_file_handler.h"
#include "../io/txt_file_handler.h"
#include "../math/stat_engine.h"
#include "../tui/console_ui.h"

#include <exception>
#include <string>
#include <vector>

class AppController {
public:
    AppController();
    ~AppController() = default;

    void run();

private:
    template <typename Func>
    void executeSafe(Func&& action) {
        try {
            action();
        }
        catch (const FileFormatException& e) {
            ui_.showError(std::string("Ошибка формата файла: ") + e.what());
        }
        catch (const FileIOException& e) {
            ui_.showError(std::string("Ошибка работы с файлом: ") + e.what());
        }
        catch (const MathDomainException& e) {
            ui_.showWarning(std::string("Математическое ограничение: ") + e.what());
        }
        catch (const DatasetException& e) {
            ui_.showWarning(std::string("Ошибка данных: ") + e.what());
        }
        catch (const std::exception& e) {
            ui_.showError(std::string("Внутренняя ошибка: ") + e.what());
        }
    }

    // Вспомогательные методы сборки UI-сводок и управления памятью
    AppStatus buildAppStatus() const;
    std::vector<SampleSummary> buildSampleSummaries() const;
    bool addSampleWithConfirm(DataSample sample);

    // Пункты главного меню
    void handleSamplesMenu();
    void handleGenerateMenu();
    void handleFilesMenu();
    void handleDescriptiveStats();
    void handleHistogram();
    void handleNormalityTests();
    void handleBivariateAnalysis();
    void handleAnova();
    void handleChangeAlpha();

    // Подсценарии управления выборками
    void handleManualSampleInput();
    void handleViewActiveSample();
    void handleAddElementToActive();
    void handleEditElementInActive();
    void handleSelectActiveSample();
    void handleRenameSample();
    void handleRemoveSample();
    void handleClearSamples();

    // Подсценарии файлового ввода-вывода и отчёта
    void loadSampleWithHandler(const IDataFileHandler& handler,
        const std::string& formatLabel);
    void saveSampleWithHandler(const IDataFileHandler& handler,
        const std::string& formatLabel);
    void handleExportReport();
    std::string buildActiveSampleReport(const DataSample& sample) const;

    static std::string formatReportDouble(double value, int precision = 4);
    static std::string formatReportPValue(double pValue);

    ConsoleUI ui_;
    DatasetManager manager_;
    StatEngine engine_;
    CsvFileHandler csvHandler_;
    TxtFileHandler txtHandler_;
};