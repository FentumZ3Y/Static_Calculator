#include "app_controller.h"

#include "../core/data_sample.h"
#include "../generators/distributions.h"
#include "../generators/i_generator.h"

#include <cmath>
#include <iomanip>
#include <locale>
#include <map>
#include <memory>
#include <sstream>
#include <utility>

AppController::AppController() : engine_(0.05) {}

void AppController::run() {
    ui_.initConsole();

    bool isRunning = true;
    while (isRunning) {
        ui_.clearScreen();
        ui_.showMainMenu(buildAppStatus());

        int choice = ui_.readMenuChoice(0, 9);
        switch (choice) {
        case 1:
            handleSamplesMenu();
            break;
        case 2:
            handleGenerateMenu();
            break;
        case 3:
            handleFilesMenu();
            break;
        case 4:
            handleDescriptiveStats();
            break;
        case 5:
            handleHistogram();
            break;
        case 6:
            handleNormalityTests();
            break;
        case 7:
            handleBivariateAnalysis();
            break;
        case 8:
            handleAnova();
            break;
        case 9:
            handleChangeAlpha();
            break;
        case 0:
            isRunning = false;
            ui_.showInfo("Завершение работы программы.");
            break;
        default:
            break;
        }
    }
}

AppStatus AppController::buildAppStatus() const {
    AppStatus status;
    status.totalSamples = manager_.count();
    status.alpha = engine_.getSignificanceLevel();

    if (manager_.hasActiveSample()) {
        const DataSample& active = manager_.getActiveSample();
        status.activeSampleName = active.GetName();
        status.activeSampleSize = static_cast<int>(active.Size());
    }

    return status;
}

std::vector<SampleSummary> AppController::buildSampleSummaries() const {
    std::vector<SampleSummary> summaries;
    std::vector<std::string> names = manager_.getSampleNames();
    std::optional<std::string> activeName = manager_.getActiveSampleName();

    summaries.reserve(names.size());
    for (const std::string& name : names) {
        const DataSample& sample = manager_.getSample(name);
        SampleSummary item;
        item.name = name;
        item.size = static_cast<int>(sample.Size());
        item.isActive = (activeName.has_value() && *activeName == name);
        summaries.push_back(std::move(item));
    }

    return summaries;
}

bool AppController::addSampleWithConfirm(DataSample sample) {
    std::string name = sample.GetName();
    bool overwrite = false;

    if (manager_.hasSample(name)) {
        overwrite = ui_.readYesNo("Выборка \"" + name + "\" уже существует. Перезаписать?");
        if (!overwrite) {
            ui_.showInfo("Операция отменена пользователем.");
            return false;
        }
    }

    manager_.addSample(std::move(sample), overwrite);
    manager_.setActiveSample(name);
    return true;
}

void AppController::handleSamplesMenu() {
    static const std::vector<std::string> items = {
        "Показать список всех выборок",
        "Ввести новую выборку вручную",
        "Просмотреть элементы активной выборки",
        "Добавить элемент в активную выборку",
        "Изменить элемент в активной выборке",
        "Выбрать активную выборку",
        "Переименовать выборку",
        "Удалить выборку",
        "Очистить все выборки"
    };

    while (true) {
        ui_.clearScreen();
        ui_.showSubMenu("УПРАВЛЕНИЕ ВЫБОРКАМИ", items);
        int choice = ui_.readMenuChoice(0, static_cast<int>(items.size()));
        if (choice == 0) {
            return;
        }

        ui_.clearScreen();
        switch (choice) {
        case 1:
            ui_.showHeader("СПИСОК ВЫБОРОК В ПАМЯТИ");
            ui_.displaySampleList(buildSampleSummaries());
            ui_.pause();
            break;
        case 2:
            handleManualSampleInput();
            ui_.pause();
            break;
        case 3:
            handleViewActiveSample();
            ui_.pause();
            break;
        case 4:
            handleAddElementToActive();
            ui_.pause();
            break;
        case 5:
            handleEditElementInActive();
            ui_.pause();
            break;
        case 6:
            handleSelectActiveSample();
            ui_.pause();
            break;
        case 7:
            handleRenameSample();
            ui_.pause();
            break;
        case 8:
            handleRemoveSample();
            ui_.pause();
            break;
        case 9:
            handleClearSamples();
            ui_.pause();
            break;
        default:
            break;
        }
    }
}

void AppController::handleManualSampleInput() {
    executeSafe([&]() {
        ui_.showHeader("РУЧНОЙ ВВОД НОВОЙ ВЫБОРКИ");
        std::string name = ui_.readString("Введите имя выборки: ");
        std::vector<double> values = ui_.readDoubleVector("Ввод числовых значений:");

        if (values.empty()) {
            ui_.showInfo("Ввод отменён: ни одного числа не введено.");
            return;
        }

        int count = static_cast<int>(values.size());
        DataSample sample(std::move(values), name);
        if (addSampleWithConfirm(std::move(sample))) {
            ui_.showSuccess("Выборка \"" + name + "\" (N = " + std::to_string(count) +
                ") добавлена и выбрана активной.");
        }
        });
}

void AppController::handleViewActiveSample() {
    executeSafe([&]() {
        const DataSample& active = manager_.getActiveSample();
        ui_.displaySampleValues(active.GetName(), active.GetSelection());
        });
}

void AppController::handleAddElementToActive() {
    executeSafe([&]() {
        ui_.showHeader("ДОБАВЛЕНИЕ ЭЛЕМЕНТА В АКТИВНУЮ ВЫБОРКУ");
        DataSample& active = manager_.getActiveSample();
        ui_.showInfo("Активная выборка: \"" + active.GetName() + "\" (N = " +
            std::to_string(active.Size()) + ")");

        if (static_cast<int>(active.Size()) >= ISampleGenerator::MAX_SAMPLE_SIZE) {
            throw DatasetException("Достигнут максимальный размер выборки (1 000 000).");
        }

        double value = ui_.readDouble("Введите новое значение: ");
        active.AddElement(value);
        ui_.showSuccess("Элемент добавлен. Новый размер выборки: N = " +
            std::to_string(active.Size()) + " (кэш сброшен).");
        });
}

void AppController::handleEditElementInActive() {
    executeSafe([&]() {
        ui_.showHeader("ИЗМЕНЕНИЕ ЭЛЕМЕНТА В АКТИВНОЙ ВЫБОРКЕ");
        DataSample& active = manager_.getActiveSample();
        int size = static_cast<int>(active.Size());

        ui_.showInfo("Активная выборка: \"" + active.GetName() + "\" (элементы 1.." +
            std::to_string(size) + ")");

        int position = ui_.readInt("Введите номер элемента [1.." + std::to_string(size) + "]: ",
            1, size);
        int index = position - 1;
        double oldValue = active.GetSelection()[index];
        ui_.showInfo("Текущее значение элемента #" + std::to_string(position) + ": " +
            formatReportDouble(oldValue, 6));

        double newValue = ui_.readDouble("Введите новое значение: ");
        active.ChangeElement(index, newValue);
        ui_.showSuccess("Элемент #" + std::to_string(position) + " обновлён (кэш сброшен).");
        });
}

void AppController::handleSelectActiveSample() {
    executeSafe([&]() {
        ui_.showHeader("ВЫБОР АКТИВНОЙ ВЫБОРКИ");
        std::vector<SampleSummary> summaries = buildSampleSummaries();
        int idx = ui_.selectSample(summaries, "Выберите номер выборки");
        if (idx < 0) {
            ui_.showInfo("Выбор отменён.");
            return;
        }

        manager_.setActiveSample(summaries[idx].name);
        ui_.showSuccess("Активной выборкой назначена \"" + summaries[idx].name + "\".");
        });
}

void AppController::handleRenameSample() {
    executeSafe([&]() {
        ui_.showHeader("ПЕРЕИМЕНОВАНИЕ ВЫБОРКИ");
        std::vector<SampleSummary> summaries = buildSampleSummaries();
        int idx = ui_.selectSample(summaries, "Выберите выборку для переименования");
        if (idx < 0) {
            ui_.showInfo("Операция отменена.");
            return;
        }

        const std::string& oldName = summaries[idx].name;
        std::string newName = ui_.readString("Введите новое имя выборки: ");
        manager_.renameSample(oldName, newName);
        ui_.showSuccess("Выборка \"" + oldName + "\" переименована в \"" + newName + "\".");
        });
}

void AppController::handleRemoveSample() {
    executeSafe([&]() {
        ui_.showHeader("УДАЛЕНИЕ ВЫБОРКИ");
        std::vector<SampleSummary> summaries = buildSampleSummaries();
        int idx = ui_.selectSample(summaries, "Выберите выборку для удаления");
        if (idx < 0) {
            ui_.showInfo("Операция отменена.");
            return;
        }

        const std::string& name = summaries[idx].name;
        if (!ui_.readYesNo("Удалить выборку \"" + name + "\"?")) {
            ui_.showInfo("Удаление отменено.");
            return;
        }

        manager_.removeSample(name);
        ui_.showSuccess("Выборка \"" + name + "\" удалена.");
        });
}

void AppController::handleClearSamples() {
    executeSafe([&]() {
        ui_.showHeader("ОЧИСТКА ПАМЯТИ");
        if (manager_.empty()) {
            ui_.showInfo("В памяти уже нет ни одной выборки.");
            return;
        }

        if (!ui_.readYesNo("Удалить все выборки (" + std::to_string(manager_.count()) + " шт.)?")) {
            ui_.showInfo("Очистка отменена.");
            return;
        }

        manager_.clear();
        ui_.showSuccess("Все выборки удалены из памяти.");
        });
}

void AppController::handleGenerateMenu() {
    static const std::vector<std::string> items = {
        "Равномерное распределение U(a, b)",
        "Нормальное распределение N(mu, sigma^2)",
        "Усечённое нормальное распределение N_[a, b](mu, sigma^2)"
    };

    while (true) {
        ui_.clearScreen();
        ui_.showSubMenu("ГЕНЕРАЦИЯ СЛУЧАЙНОЙ ВЫБОРКИ", items);
        int choice = ui_.readMenuChoice(0, static_cast<int>(items.size()));
        if (choice == 0) {
            return;
        }

        ui_.clearScreen();
        executeSafe([&]() {
            if (choice == 1) {
                ui_.showHeader("ГЕНЕРАЦИЯ: РАВНОМЕРНОЕ РАСПРЕДЕЛЕНИЕ U(a, b)");
            }
            else if (choice == 2) {
                ui_.showHeader("ГЕНЕРАЦИЯ: НОРМАЛЬНОЕ РАСПРЕДЕЛЕНИЕ N(mu, sigma^2)");
            }
            else {
                ui_.showHeader("ГЕНЕРАЦИЯ: УСЕЧЁННОЕ НОРМАЛЬНОЕ N_[a, b](mu, sigma^2)");
            }

            std::string name = ui_.readString("Введите имя новой выборки: ");
            int count = ui_.readInt(
                "Объём выборки [1.." + std::to_string(ISampleGenerator::MAX_SAMPLE_SIZE) + "]: ",
                1, ISampleGenerator::MAX_SAMPLE_SIZE);

            std::unique_ptr<ISampleGenerator> generator;
            if (choice == 1) {
                double a = ui_.readDouble("Нижняя граница (a): ");
                double b = ui_.readDouble("Верхняя граница (b): ");
                generator = std::make_unique<UniformGenerator>(a, b);
            }
            else if (choice == 2) {
                double mu = ui_.readDouble("Математическое ожидание (mu): ");
                double sigma = ui_.readDouble("Стандартное отклонение (sigma > 0): ");
                generator = std::make_unique<NormalGenerator>(mu, sigma);
            }
            else {
                double mu = ui_.readDouble("Математическое ожидание (mu): ");
                double sigma = ui_.readDouble("Стандартное отклонение (sigma > 0): ");
                double a = ui_.readDouble("Нижняя граница диапазона (a): ");
                double b = ui_.readDouble("Верхняя граница диапазона (b): ");
                generator = std::make_unique<TruncatedNormalGenerator>(mu, sigma, a, b);
            }

            DataSample sample = generator->generate(count, name);
            if (addSampleWithConfirm(std::move(sample))) {
                ui_.showSuccess("Выборка \"" + name + "\" (N = " + std::to_string(count) +
                    ") сгенерирована и выбрана активной.");
            }
            });
        ui_.pause();
    }
}

void AppController::handleFilesMenu() {
    static const std::vector<std::string> items = {
        "Загрузить выборку из CSV-файла (.csv)",
        "Загрузить выборку из TXT-файла (.txt)",
        "Сохранить активную выборку в CSV-файл (.csv)",
        "Сохранить активную выборку в TXT-файл (.txt)",
        "Экспортировать сводный статистический отчёт (.txt)"
    };

    while (true) {
        ui_.clearScreen();
        ui_.showSubMenu("РАБОТА С ФАЙЛАМИ И ОТЧЁТАМИ", items);
        int choice = ui_.readMenuChoice(0, static_cast<int>(items.size()));
        if (choice == 0) {
            return;
        }

        ui_.clearScreen();
        switch (choice) {
        case 1:
            loadSampleWithHandler(csvHandler_, "CSV");
            ui_.pause();
            break;
        case 2:
            loadSampleWithHandler(txtHandler_, "TXT");
            ui_.pause();
            break;
        case 3:
            saveSampleWithHandler(csvHandler_, "CSV");
            ui_.pause();
            break;
        case 4:
            saveSampleWithHandler(txtHandler_, "TXT");
            ui_.pause();
            break;
        case 5:
            handleExportReport();
            ui_.pause();
            break;
        default:
            break;
        }
    }
}

void AppController::loadSampleWithHandler(const IDataFileHandler& handler,
    const std::string& formatLabel) {
    executeSafe([&]() {
        ui_.showHeader("ЗАГРУЗКА ВЫБОРКИ ИЗ " + formatLabel + "-ФАЙЛА");
        std::string path = ui_.readString("Введите путь к файлу: ");
        std::string customName = ui_.readString(
            "Имя выборки (Enter - определить автоматически): ", true);

        DataSample loaded = handler.load(path, customName);
        std::string finalName = loaded.GetName();
        int count = static_cast<int>(loaded.Size());

        if (addSampleWithConfirm(std::move(loaded))) {
            ui_.showSuccess("Выборка \"" + finalName + "\" (N = " + std::to_string(count) +
                ") загружена из файла и выбрана активной.");
        }
        });
}

void AppController::saveSampleWithHandler(const IDataFileHandler& handler,
    const std::string& formatLabel) {
    executeSafe([&]() {
        ui_.showHeader("СОХРАНЕНИЕ АКТИВНОЙ ВЫБОРКИ В " + formatLabel);
        const DataSample& active = manager_.getActiveSample();
        ui_.showInfo("Активная выборка: \"" + active.GetName() + "\" (N = " +
            std::to_string(active.Size()) + ")");

        std::string path = ui_.readString("Введите путь для сохранения файла: ");
        handler.save(active, path);
        ui_.showSuccess("Выборка \"" + active.GetName() + "\" сохранена в \"" + path + "\".");
        });
}

void AppController::handleExportReport() {
    executeSafe([&]() {
        ui_.showHeader("ЭКСПОРТ СВОДНОГО СТАТИСТИЧЕСКОГО ОТЧЁТА");
        const DataSample& active = manager_.getActiveSample();
        ui_.showInfo("Активная выборка: \"" + active.GetName() + "\" (N = " +
            std::to_string(active.Size()) + ")");

        std::string path = ui_.readString("Введите путь для сохранения отчёта (.txt): ");
        std::string report = buildActiveSampleReport(active);
        txtHandler_.saveReport(path, report);
        ui_.showSuccess("Статистический отчёт сохранён в \"" + path + "\".");
        });
}

std::string AppController::buildActiveSampleReport(const DataSample& sample) const {
    std::ostringstream oss;
    oss.imbue(std::locale::classic());

    oss << "====================================================================\n";
    oss << "                 СТАТИСТИЧЕСКИЙ ОТЧЁТ ПО ВЫБОРКЕ\n";
    oss << "====================================================================\n";
    oss << "Имя выборки:        " << sample.GetName() << "\n";
    oss << "Объём выборки (N):  " << sample.Size() << "\n";
    oss << "Уровень значимости: alpha = "
        << formatReportDouble(engine_.getSignificanceLevel(), 4) << "\n\n";

    // 1. Описательная статистика
    oss << "1. ОПИСАТЕЛЬНАЯ СТАТИСТИКА\n";
    oss << "--------------------------------------------------------------------\n";
    std::map<std::string, std::string> uniErrors;
    std::map<std::string, double> uniResults = engine_.calculateAllUnivariate(sample, &uniErrors);

    static const std::vector<std::pair<std::string, std::string>> uniLabels = {
        { "Min", "Минимум (min)" },
        { "Max", "Максимум (max)" },
        { "Range", "Размах (R)" },
        { "Mean", "Среднее арифметическое" },
        { "Median", "Медиана (Me)" },
        { "Mode", "Мода (Mo)" },
        { "Q1", "Первый квартиль (Q1)" },
        { "Q2", "Второй квартиль (Q2)" },
        { "Q3", "Третий квартиль (Q3)" },
        { "IQR", "Межквартильный размах (IQR)" },
        { "SampleVariance", "Исправленная дисперсия (s^2)" },
        { "PopulationVariance", "Выборочная дисперсия (D)" },
        { "SampleStdDev", "Стандартное отклонение (испр., s)" },
        { "PopulationStdDev", "Стандартное отклонение (смещ.)" },
        { "Skewness", "Коэффициент асимметрии (As)" },
        { "Kurtosis", "Коэффициент эксцесса (Ex)" }
    };

    for (const auto& item : uniLabels) {
        auto itVal = uniResults.find(item.first);
        auto itErr = uniErrors.find(item.first);
        if (itVal != uniResults.end()) {
            oss << "  " << item.second << ": " << formatReportDouble(itVal->second, 4) << "\n";
        }
        else if (itErr != uniErrors.end()) {
            oss << "  " << item.second << ": Не определено (" << itErr->second << ")\n";
        }
    }
    oss << "\n";

    // 2. Интервальный ряд (гистограмма)
    oss << "2. ИНТЕРВАЛЬНЫЙ РЯД (ПРАВИЛО СТЁРДЖЕСА)\n";
    oss << "--------------------------------------------------------------------\n";
    try {
        HistogramResult hist = engine_.buildHistogram(sample);
        oss << "  Число интервалов: " << hist.bins.size()
            << " | Шаг h = " << formatReportDouble(hist.binWidth, 4) << "\n";
        for (std::size_t i = 0; i < hist.bins.size(); ++i) {
            const HistogramBin& bin = hist.bins[i];
            char rightBracket = (i + 1 == hist.bins.size()) ? ']' : ')';
            oss << "  [" << formatReportDouble(bin.lowerBound, 3) << "; "
                << formatReportDouble(bin.upperBound, 3) << rightBracket
                << " -> n = " << bin.count
                << " (" << formatReportDouble(bin.relativeFrequency * 100.0, 1) << "%)\n";
        }
    }
    catch (const MathDomainException& e) {
        oss << "  Интервальный ряд не построен: " << e.what() << "\n";
    }
    oss << "\n";

    // 3. Проверка на нормальность
    oss << "3. ПРОВЕРКА ГИПОТЕЗЫ О НОРМАЛЬНОСТИ РАСПРЕДЕЛЕНИЯ\n";
    oss << "--------------------------------------------------------------------\n";
    std::map<std::string, std::string> normErrors;
    std::map<std::string, NormalityTestResult> normResults =
        engine_.calculateAllNormality(sample, &normErrors);

    for (const auto& entry : normResults) {
        const NormalityTestResult& r = entry.second;
        oss << "  " << r.testName << ":\n";
        oss << "    Статистика = " << formatReportDouble(r.statistic, 4)
            << " | df = " << r.degreesOfFreedom
            << " | p-value = " << formatReportPValue(r.pValue)
            << " | Вердикт: "
            << (r.isNormal ? "нормальное (H0 не отвергается)"
                : "не нормальное (H0 отвергается)")
            << "\n";
    }
    for (const auto& entry : normErrors) {
        oss << "  " << entry.first << ": Неприменим (" << entry.second << ")\n";
    }

    oss << "====================================================================\n";
    return oss.str();
}

void AppController::handleDescriptiveStats() {
    ui_.clearScreen();
    executeSafe([&]() {
        const DataSample& active = manager_.getActiveSample();
        std::map<std::string, std::string> errors;
        std::map<std::string, double> results = engine_.calculateAllUnivariate(active, &errors);
        ui_.displayUnivariateStats(active.GetName(), static_cast<int>(active.Size()),
            results, errors);
        });
    ui_.pause();
}

void AppController::handleHistogram() {
    ui_.clearScreen();
    executeSafe([&]() {
        const DataSample& active = manager_.getActiveSample();
        HistogramResult histogram = engine_.buildHistogram(active);
        ui_.displayHistogram(active.GetName(), histogram);
        });
    ui_.pause();
}

void AppController::handleNormalityTests() {
    ui_.clearScreen();
    executeSafe([&]() {
        const DataSample& active = manager_.getActiveSample();
        std::map<std::string, std::string> errors;
        std::map<std::string, NormalityTestResult> results =
            engine_.calculateAllNormality(active, &errors);
        ui_.displayNormalityTests(active.GetName(), static_cast<int>(active.Size()),
            results, errors);
        });
    ui_.pause();
}

void AppController::handleBivariateAnalysis() {
    ui_.clearScreen();
    executeSafe([&]() {
        ui_.showHeader("ДВУХВЫБОРОЧНЫЙ АНАЛИЗ (КОРРЕЛЯЦИИ И РЕГРЕССИЯ)");
        if (manager_.count() < 2) {
            ui_.showWarning("Для двухвыборочного анализа требуется минимум 2 выборки в памяти.");
            return;
        }

        std::vector<SampleSummary> summaries = buildSampleSummaries();
        int idxX = ui_.selectSample(summaries, "Выберите выборку X (аргумент)");
        if (idxX < 0) {
            ui_.showInfo("Операция отменена.");
            return;
        }

        int idxY = ui_.selectSample(summaries, "Выберите выборку Y (зависимая переменная)");
        if (idxY < 0) {
            ui_.showInfo("Операция отменена.");
            return;
        }

        const DataSample& sampleX = manager_.getSample(summaries[idxX].name);
        const DataSample& sampleY = manager_.getSample(summaries[idxY].name);

        if (sampleX.Size() != sampleY.Size()) {
            throw MathDomainException(
                "Выборки X (N = " + std::to_string(sampleX.Size()) + ") и Y (N = " +
                std::to_string(sampleY.Size()) + ") имеют разный размер.");
        }

        ui_.clearScreen();
        std::map<std::string, std::string> corrErrors;
        std::map<std::string, double> corrResults =
            engine_.calculateAllBivariate(sampleX, sampleY, &corrErrors);

        ui_.displayBivariateStats(sampleX.GetName(), sampleY.GetName(),
            static_cast<int>(sampleX.Size()),
            corrResults, corrErrors);

        try {
            RegressionResult reg = engine_.calculateRegression("Linear", sampleX, sampleY);
            ui_.displayRegression(sampleX.GetName(), sampleY.GetName(), reg);
        }
        catch (const MathDomainException& e) {
            ui_.showWarning(std::string("Линейная регрессия не построена: ") + e.what());
        }
        });
    ui_.pause();
}

void AppController::handleAnova() {
    ui_.clearScreen();
    executeSafe([&]() {
        ui_.showHeader("ОДНОФАКТОРНЫЙ ДИСПЕРСИОННЫЙ АНАЛИЗ (ONE-WAY ANOVA)");
        std::vector<SampleSummary> summaries = buildSampleSummaries();
        std::vector<int> selectedIndices = ui_.selectMultipleSamples(
            summaries, 2, "Выберите группы для сравнения");

        if (selectedIndices.empty()) {
            ui_.showInfo("Операция отменена.");
            return;
        }

        std::vector<std::string> groupNames;
        groupNames.reserve(selectedIndices.size());
        for (int idx : selectedIndices) {
            groupNames.push_back(summaries[idx].name);
        }

        auto groups = manager_.getSamples(groupNames);
        AnovaResult result = engine_.calculateMultivariate("OneWayAnova", groups);

        ui_.clearScreen();
        ui_.displayAnova(groupNames, result, engine_.getSignificanceLevel());
        });
    ui_.pause();
}

void AppController::handleChangeAlpha() {
    ui_.clearScreen();
    executeSafe([&]() {
        ui_.showHeader("НАСТРОЙКА УРОВНЯ ЗНАЧИМОСТИ (alpha)");
        ui_.showInfo("Текущее значение: alpha = " +
            formatReportDouble(engine_.getSignificanceLevel(), 4));

        double newAlpha = ui_.readDouble("Введите новый уровень значимости (0 < alpha < 1): ");
        engine_.setSignificanceLevel(newAlpha);
        ui_.showSuccess("Уровень значимости обновлён: alpha = " +
            formatReportDouble(engine_.getSignificanceLevel(), 4));
        });
    ui_.pause();
}

std::string AppController::formatReportDouble(double value, int precision) {
    if (std::isnan(value)) {
        return "NaN";
    }
    if (std::isinf(value)) {
        return (value > 0.0) ? "+inf" : "-inf";
    }

    double zeroThreshold = std::pow(10.0, -(precision + 1));
    if (std::abs(value) < zeroThreshold) {
        value = 0.0;
    }

    std::ostringstream oss;
    oss.imbue(std::locale::classic());
    oss << std::fixed << std::setprecision(precision) << value;
    return oss.str();
}

std::string AppController::formatReportPValue(double pValue) {
    if (std::isnan(pValue)) {
        return "NaN";
    }
    if (pValue > 0.0 && pValue < 0.0001) {
        std::ostringstream oss;
        oss.imbue(std::locale::classic());
        oss << std::scientific << std::setprecision(2) << pValue;
        return oss.str();
    }
    return formatReportDouble(pValue, 4);
}