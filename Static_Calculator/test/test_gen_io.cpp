#include "test_runner.h"

#include "../core/data_sample.h"
#include "../core/exceptions.h"
#include "../generators/distributions.h"
#include "../generators/i_generator.h"
#include "../io/csv_file_handler.h"
#include "../io/i_file_handler.h"
#include "../io/txt_file_handler.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

    namespace fs = std::filesystem;

    // RAII-обёртка для временных файлов: гарантированно удаляет файл после теста.
    class TempFileGuard {
    public:
        explicit TempFileGuard(const std::string& filename)
            : path_(fs::temp_directory_path() / ("statcalc_test_" + filename)) {
        }

        ~TempFileGuard() {
            std::error_code ec;
            fs::remove(path_, ec);
        }

        TempFileGuard(const TempFileGuard&) = delete;
        TempFileGuard& operator=(const TempFileGuard&) = delete;

        std::string str() const {
            return path_.string();
        }

        void writeBytes(const std::string& content) const {
            std::ofstream out(path_, std::ios::binary | std::ios::trunc);
            if (!out) {
                throw TestFailure("Не удалось создать временный файл: " + path_.string());
            }
            out.write(content.data(), static_cast<std::streamsize>(content.size()));
        }

        std::string readBytes() const {
            std::ifstream in(path_, std::ios::binary);
            if (!in) {
                throw TestFailure("Не удалось прочитать временный файл: " + path_.string());
            }
            std::ostringstream oss;
            oss << in.rdbuf();
            return oss.str();
        }

    private:
        fs::path path_;
    };

    double computeMean(const std::vector<double>& values) {
        double sum = 0.0;
        for (double v : values) {
            sum += v;
        }
        return sum / static_cast<double>(values.size());
    }

    double computeVariance(const std::vector<double>& values, double mean) {
        double sumSq = 0.0;
        for (double v : values) {
            double d = v - mean;
            sumSq += d * d;
        }
        return sumSq / static_cast<double>(values.size() - 1);
    }

} // namespace

void runGenIoTests(TestRunner& runner) {
    runner.beginSuite("БЛОК 4: ГЕНЕРАТОРЫ (/generators) И ФАЙЛОВЫЙ ВВОД-ВЫВОД (/io)");

    // --- Генераторы случайных выборок (/generators) ---

    runner.runTest("UniformGenerator: диапазон [a, b], воспроизводимость по seed и моменты", []() {
        const double a = 2.0;
        const double b = 10.0;
        const std::size_t n = 20000;

        UniformGenerator g1(a, b, 42u);
        UniformGenerator g2(a, b, 42u);
        UniformGenerator g3(a, b, 99u);

        DataSample s1 = g1.generate(n, "i");
        DataSample s2 = g2.generate(n, "i");
        DataSample s3 = g3.generate(n, "i");

        CHECK_EQ(static_cast<int>(s1.Size()), static_cast<int>(n));
        CHECK_EQ(static_cast<int>(s2.Size()), static_cast<int>(n));

        const auto& v1 = s1.GetSelection();
        const auto& v2 = s2.GetSelection();
        const auto& v3 = s3.GetSelection();

        bool differsFromOtherSeed = false;
        for (std::size_t i = 0; i < n; ++i) {
            CHECK_TRUE(v1[i] >= a && v1[i] <= b);
            CHECK_NEAR(v1[i], v2[i], TEST_EPSILON);
            if (std::abs(v1[i] - v3[i]) > TEST_EPSILON) {
                differsFromOtherSeed = true;
            }
        }
        CHECK_TRUE(differsFromOtherSeed);

        // Теоретические моменты U(2, 10): E[X] = 6.0, Var[X] = 64 / 12 = 5.3333...
        const double mean = computeMean(v1);
        const double var = computeVariance(v1, mean);
        CHECK_NEAR(mean, 6.0, 0.1);
        CHECK_NEAR(var, 64.0 / 12.0, 0.25);
        });

    runner.runTest("NormalGenerator: воспроизводимость по seed и сходимость к (mu, sigma)", []() {
        const double mu = 10.0;
        const double sigma = 2.5;
        const std::size_t n = 20000;

        NormalGenerator g1(mu, sigma, 123u);
        NormalGenerator g2(mu, sigma, 123u);

        DataSample s1 = g1.generate(n, "i");
        DataSample s2 = g2.generate(n, "i");

        CHECK_EQ(static_cast<int>(s1.Size()), static_cast<int>(n));

        const auto& v1 = s1.GetSelection();
        const auto& v2 = s2.GetSelection();
        for (std::size_t i = 0; i < n; ++i) {
            CHECK_TRUE(std::isfinite(v1[i]));
            CHECK_NEAR(v1[i], v2[i], TEST_EPSILON);
        }

        const double mean = computeMean(v1);
        const double stdDev = std::sqrt(computeVariance(v1, mean));
        CHECK_NEAR(mean, mu, 0.1);
        CHECK_NEAR(stdDev, sigma, 0.1);
        });

    runner.runTest("TruncatedNormalGenerator: строгое попадание в [a, b] и односторонний хвост", []() {
        // Симметричное усечение N(0, 1) на [-1.5, 1.5]
        TruncatedNormalGenerator symGen1(0.0, 1.0, -1.5, 1.5, 77u);
        TruncatedNormalGenerator symGen2(0.0, 1.0, -1.5, 1.5, 77u);

        DataSample sym1 = symGen1.generate(5000, "i");
        DataSample sym2 = symGen2.generate(5000, "i");

        const auto& vs1 = sym1.GetSelection();
        const auto& vs2 = sym2.GetSelection();
        for (std::size_t i = 0; i < vs1.size(); ++i) {
            CHECK_TRUE(std::isfinite(vs1[i]));
            CHECK_TRUE(vs1[i] >= -1.5 && vs1[i] <= 1.5);
            CHECK_NEAR(vs1[i], vs2[i], TEST_EPSILON);
        }
        CHECK_NEAR(computeMean(vs1), 0.0, 0.08);

        // Правый хвост N(0, 1) на [3.0, 6.0] (проверка численной устойчивости в хвосте)
        TruncatedNormalGenerator tailGen(0.0, 1.0, 3.0, 6.0, 55u);
        DataSample tail = tailGen.generate(2000, "i");
        for (double v : tail.GetSelection()) {
            CHECK_TRUE(std::isfinite(v));
            CHECK_TRUE(v >= 3.0 && v <= 6.0);
        }
        });

    runner.runTest("ISampleGenerator: полиморфный вызов через базовый интерфейс", []() {
        std::vector<std::unique_ptr<ISampleGenerator>> generators;
        generators.push_back(std::make_unique<UniformGenerator>(0.0, 1.0, 1u));
        generators.push_back(std::make_unique<NormalGenerator>(0.0, 1.0, 2u));
        generators.push_back(std::make_unique<TruncatedNormalGenerator>(0.0, 1.0, -2.0, 2.0, 3u));

        for (const auto& gen : generators) {
            DataSample sample = gen->generate(50, "i");
            CHECK_EQ(static_cast<int>(sample.Size()), 50);
        }
        });

    runner.runTest("Генераторы: некорректные параметры и объём N (MathDomainException)", []() {
        CHECK_THROWS(UniformGenerator(5.0, 5.0), MathDomainException);
        CHECK_THROWS(UniformGenerator(10.0, 2.0), MathDomainException);

        CHECK_THROWS(NormalGenerator(0.0, 0.0), MathDomainException);
        CHECK_THROWS(NormalGenerator(0.0, -1.5), MathDomainException);

        CHECK_THROWS(TruncatedNormalGenerator(0.0, 0.0, -1.0, 1.0), MathDomainException);
        CHECK_THROWS(TruncatedNormalGenerator(0.0, -1.0, -1.0, 1.0), MathDomainException);
        CHECK_THROWS(TruncatedNormalGenerator(0.0, 1.0, 2.0, 2.0), MathDomainException);
        CHECK_THROWS(TruncatedNormalGenerator(0.0, 1.0, 3.0, 1.0), MathDomainException);

        // Запредельный хвост (> 37.5 sigma), где вероятность интервала вырождается в 0
        CHECK_THROWS(TruncatedNormalGenerator(0.0, 1.0, 40.0, 45.0), MathDomainException);

        UniformGenerator uGen(0.0, 1.0, 1u);
        NormalGenerator nGen(0.0, 1.0, 1u);
        TruncatedNormalGenerator tGen(0.0, 1.0, -1.0, 1.0, 1u);

        CHECK_THROWS(uGen.generate(0, "i"), MathDomainException);
        CHECK_THROWS(uGen.generate(1000001, "i"), MathDomainException);
        CHECK_THROWS(nGen.generate(0, "i"), MathDomainException);
        CHECK_THROWS(nGen.generate(1000001, "i"), MathDomainException);
        CHECK_THROWS(tGen.generate(0, "i"), MathDomainException);
        CHECK_THROWS(tGen.generate(1000001, "i"), MathDomainException);
        });

    // --- Файловый ввод-вывод (/io) ---

    runner.runTest("TxtFileHandler: цикл save -> load с сохранением точности", []() {
        TempFileGuard file("roundtrip.txt");
        TxtFileHandler handler;

        const std::vector<double> expected = { -123.456789, 0.0, 3.1415926535, 1.25e-5, 987654.321 };
        DataSample original(expected, "txt_orig");

        handler.save(original, file.str());
        DataSample loaded = handler.load(file.str());

        CHECK_EQ(static_cast<int>(loaded.Size()), static_cast<int>(expected.size()));
        const auto& actual = loaded.GetSelection();
        for (std::size_t i = 0; i < expected.size(); ++i) {
            CHECK_NEAR(actual[i], expected[i], 1e-6);
        }
        });

    runner.runTest("TxtFileHandler: UTF-8 BOM, CRLF, табуляции и пустые строки", []() {
        TempFileGuard file("messy.txt");
        file.writeBytes("\xEF\xBB\xBF  1.5\t-2.25  \r\n\r\n  3.75  \n  4e2 \r\n");

        TxtFileHandler handler;
        DataSample loaded = handler.load(file.str());

        const auto& v = loaded.GetSelection();
        CHECK_EQ(static_cast<int>(v.size()), 4);
        CHECK_NEAR(v[0], 1.5, TEST_EPSILON);
        CHECK_NEAR(v[1], -2.25, TEST_EPSILON);
        CHECK_NEAR(v[2], 3.75, TEST_EPSILON);
        CHECK_NEAR(v[3], 400.0, TEST_EPSILON);
        });

    runner.runTest("TxtFileHandler: saveReport корректно записывает текст отчёта", []() {
        TempFileGuard file("report.txt");
        TxtFileHandler handler;

        const std::string report = "ОТЧЁТ ПО ВЫБОРКЕ\nСреднее: 5.0000\nМедиана: 4.0000\n";
        handler.saveReport(file.str(), report);

        const std::string content = file.readBytes();
        CHECK_TRUE(content.find("ОТЧЁТ ПО ВЫБОРКЕ") != std::string::npos);
        CHECK_TRUE(content.find("5.0000") != std::string::npos);
        CHECK_TRUE(content.find("4.0000") != std::string::npos);
        });

    runner.runTest("CsvFileHandler: цикл save -> load с запятой и точкой с запятой", []() {
        TempFileGuard commaFile("comma.csv");
        TempFileGuard semiFile("semi.csv");

        CsvFileHandler commaHandler(',');
        CsvFileHandler semiHandler(';');

        const std::vector<double> expected = { 1.25, -0.5, 42.125, 100.0 };
        DataSample original(expected, "csv_orig");

        commaHandler.save(original, commaFile.str());
        semiHandler.save(original, semiFile.str());

        // Загружаем оба файла дефолтным хендлером (проверка автоопределения ',' и ';')
        CsvFileHandler autoHandler;
        DataSample loadedComma = autoHandler.load(commaFile.str());
        DataSample loadedSemi = autoHandler.load(semiFile.str());

        CHECK_EQ(static_cast<int>(loadedComma.Size()), static_cast<int>(expected.size()));
        CHECK_EQ(static_cast<int>(loadedSemi.Size()), static_cast<int>(expected.size()));
        for (std::size_t i = 0; i < expected.size(); ++i) {
            CHECK_NEAR(loadedComma.GetSelection()[i], expected[i], 1e-6);
            CHECK_NEAR(loadedSemi.GetSelection()[i], expected[i], 1e-6);
        }
        });

    runner.runTest("CsvFileHandler: заголовок, UTF-8 BOM, CRLF и разделитель ';'", []() {
        TempFileGuard file("header_semi.csv");
        file.writeBytes("\xEF\xBB\xBFvalue;second\r\n1.5;2.5\r\n3.5;4.5\r\n\r\n");

        CsvFileHandler handler;
        DataSample loaded = handler.load(file.str());

        const auto& v = loaded.GetSelection();
        CHECK_EQ(static_cast<int>(v.size()), 4);
        CHECK_NEAR(v[0], 1.5, TEST_EPSILON);
        CHECK_NEAR(v[1], 2.5, TEST_EPSILON);
        CHECK_NEAR(v[2], 3.5, TEST_EPSILON);
        CHECK_NEAR(v[3], 4.5, TEST_EPSILON);
        });

    runner.runTest("IDataFileHandler: полиморфная работа с TXT и CSV", []() {
        TempFileGuard txtFile("poly.txt");
        TempFileGuard csvFile("poly.csv");

        TxtFileHandler txtHandler;
        CsvFileHandler csvHandler;
        const IDataFileHandler* handlers[2] = { &txtHandler, &csvHandler };
        const std::string paths[2] = { txtFile.str(), csvFile.str() };

        DataSample src({ 10.0, 20.0, 30.0 }, "poly");
        for (int i = 0; i < 2; ++i) {
            handlers[i]->save(src, paths[i]);
            DataSample dst = handlers[i]->load(paths[i]);
            CHECK_EQ(static_cast<int>(dst.Size()), 3);
            CHECK_NEAR(dst.GetSelection()[1], 20.0, 1e-6);
        }
        });

    runner.runTest("Файлы: несуществующий файл и путь вызывают FileIOException", []() {
        TxtFileHandler txtHandler;
        CsvFileHandler csvHandler;

        const std::string missing = (fs::temp_directory_path() / "statcalc_definitely_missing_999.txt").string();
        const std::string badDir = (fs::temp_directory_path() / "statcalc_no_such_dir_999" / "out.txt").string();
        DataSample sample({ 1.0, 2.0 }, "s");

        CHECK_THROWS(txtHandler.load(missing), FileIOException);
        CHECK_THROWS(csvHandler.load(missing), FileIOException);
        CHECK_THROWS(txtHandler.save(sample, badDir), FileIOException);
        CHECK_THROWS(csvHandler.save(sample, badDir), FileIOException);
        });

    runner.runTest("Файлы: ошибки формата (пустой, мусор, пустые ячейки, NaN/Inf, разделитель)", []() {
        TxtFileHandler txtHandler;
        CsvFileHandler csvHandler;

        TempFileGuard emptyFile("empty.txt");
        emptyFile.writeBytes("   \r\n\t  \n");
        CHECK_THROWS(txtHandler.load(emptyFile.str()), FileFormatException);
        CHECK_THROWS(csvHandler.load(emptyFile.str()), FileFormatException);

        TempFileGuard headerOnly("header_only.csv");
        headerOnly.writeBytes("col1,col2\r\n");
        CHECK_THROWS(csvHandler.load(headerOnly.str()), FileFormatException);

        TempFileGuard emptyCell("empty_cell.csv");
        emptyCell.writeBytes("1.0,,3.0\n");
        CHECK_THROWS(csvHandler.load(emptyCell.str()), FileFormatException);

        TempFileGuard garbageTxt("garbage.txt");
        garbageTxt.writeBytes("1.0 12.5abc 3.0\n");
        CHECK_THROWS(txtHandler.load(garbageTxt.str()), FileFormatException);

        TempFileGuard garbageCsv("garbage.csv");
        garbageCsv.writeBytes("1.0,12.5abc,3.0\n");
        CHECK_THROWS(csvHandler.load(garbageCsv.str()), FileFormatException);

        TempFileGuard nanFile("nan.txt");
        nanFile.writeBytes("1.0 NaN 3.0\n");
        CHECK_THROWS(txtHandler.load(nanFile.str()), FileFormatException);
        CHECK_THROWS(csvHandler.load(nanFile.str()), FileFormatException);

        TempFileGuard infFile("inf.csv");
        infFile.writeBytes("1.0,inf,3.0\n");
        CHECK_THROWS(txtHandler.load(infFile.str()), FileFormatException);
        CHECK_THROWS(csvHandler.load(infFile.str()), FileFormatException);

        CHECK_THROWS(CsvFileHandler('.'), std::invalid_argument);
        CHECK_THROWS(CsvFileHandler('\n'), std::invalid_argument);
        });
}