#include "test_runner.h"

#include "../core/data_sample.h"
#include "../core/dataset_manager.h"
#include "../core/exceptions.h"

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

void runCoreTests(TestRunner& runner) {
    runner.beginSuite("БЛОК 1: ЯДРО (/core) — DataSample и DatasetManager");

    // --- Тесты DataSample ---

    runner.runTest("DataSample: создание, имя, размер и сохранение исходного порядка", []() {
        DataSample sample({ 3.5, -1.0, 2.25 }, "sample_1");

        CHECK_EQ(sample.GetName(), std::string("sample_1"));
        CHECK_EQ(static_cast<int>(sample.Size()), 3);

        const std::vector<double>& raw = sample.GetSelection();
        CHECK_NEAR(raw[0], 3.5, TEST_EPSILON);
        CHECK_NEAR(raw[1], -1.0, TEST_EPSILON);
        CHECK_NEAR(raw[2], 2.25, TEST_EPSILON);
        });

    runner.runTest("DataSample: GetSortSelection сортирует без изменения исходного вектора", []() {
        DataSample sample({ 10.0, 2.0, 5.0, -3.0 }, "unsorted");

        const std::vector<double>& sorted = sample.GetSortSelection();
        CHECK_EQ(static_cast<int>(sorted.size()), 4);
        CHECK_NEAR(sorted[0], -3.0, TEST_EPSILON);
        CHECK_NEAR(sorted[1], 2.0, TEST_EPSILON);
        CHECK_NEAR(sorted[2], 5.0, TEST_EPSILON);
        CHECK_NEAR(sorted[3], 10.0, TEST_EPSILON);

        const std::vector<double>& raw = sample.GetSelection();
        CHECK_NEAR(raw[0], 10.0, TEST_EPSILON);
        CHECK_NEAR(raw[3], -3.0, TEST_EPSILON);
        });

    runner.runTest("DataSample: запись и чтение кэша статистик", []() {
        DataSample sample({ 1.0, 2.0, 3.0 }, "cache_test");

        CHECK_FALSE(sample.GetCachedStat("Mean").has_value());

        sample.SetCachedStat("Mean", 2.0);
        auto cached = sample.GetCachedStat("Mean");
        CHECK_TRUE(cached.has_value());
        CHECK_NEAR(*cached, 2.0, TEST_EPSILON);
        CHECK_FALSE(sample.GetCachedStat("Median").has_value());
        });

    runner.runTest("DataSample: AddElement добавляет элемент и сбрасывает кэш", []() {
        DataSample sample({ 4.0, 1.0, 3.0 }, "add_test");
        sample.SetCachedStat("Mean", 2.666666667);
        (void)sample.GetSortSelection();

        sample.AddElement(-2.0);

        CHECK_EQ(static_cast<int>(sample.Size()), 4);
        CHECK_NEAR(sample.GetSelection()[3], -2.0, TEST_EPSILON);
        CHECK_FALSE(sample.GetCachedStat("Mean").has_value());
        CHECK_NEAR(sample.GetSortSelection()[0], -2.0, TEST_EPSILON);
        });

    runner.runTest("DataSample: ChangeElement обновляет элемент и сбрасывает кэш", []() {
        DataSample sample({ 1.0, 2.0, 3.0 }, "edit_test");
        sample.SetCachedStat("Mean", 2.0);
        (void)sample.GetSortSelection();

        sample.ChangeElement(0, 50.0);

        CHECK_NEAR(sample.GetSelection()[0], 50.0, TEST_EPSILON);
        CHECK_FALSE(sample.GetCachedStat("Mean").has_value());
        CHECK_NEAR(sample.GetSortSelection()[2], 50.0, TEST_EPSILON);
        });

    runner.runTest("DataSample: перемещение (std::move) сохраняет данные и кэш", []() {
        DataSample original({ 5.0, 1.0, 3.0 }, "move_src");
        original.SetCachedStat("Mean", 3.0);

        DataSample moved(std::move(original));

        CHECK_EQ(moved.GetName(), std::string("move_src"));
        CHECK_EQ(static_cast<int>(moved.Size()), 3);
        auto cached = moved.GetCachedStat("Mean");
        CHECK_TRUE(cached.has_value());
        CHECK_NEAR(*cached, 3.0, TEST_EPSILON);
        });

    runner.runTest("DataSample: пустой вектор в конструкторе вызывает исключение", []() {
        CHECK_THROWS_ANY(DataSample(std::vector<double>{}, "empty"));
        });

    runner.runTest("DataSample: ChangeElement вне границ вызывает std::out_of_range", []() {
        DataSample sample({ 1.0, 2.0, 3.0 }, "bounds");
        CHECK_THROWS(sample.ChangeElement(3, 9.0), std::out_of_range);
        CHECK_THROWS(sample.ChangeElement(100, 9.0), std::out_of_range);
        });

    // --- Тесты DatasetManager ---

    runner.runTest("DatasetManager: пустое состояние при создании", []() {
        DatasetManager manager;

        CHECK_TRUE(manager.empty());
        CHECK_EQ(static_cast<int>(manager.count()), 0);
        CHECK_FALSE(manager.hasActiveSample());
        CHECK_FALSE(manager.getActiveSampleName().has_value());
        CHECK_THROWS(manager.getActiveSample(), DatasetException);
        });

    runner.runTest("DatasetManager: добавление, поиск и выбор активной выборки", []() {
        DatasetManager manager;
        manager.addSample(DataSample({ 1.0, 2.0 }, "A"));
        manager.addSample(DataSample({ 3.0, 4.0, 5.0 }, "B"));

        CHECK_FALSE(manager.empty());
        CHECK_EQ(static_cast<int>(manager.count()), 2);
        CHECK_TRUE(manager.hasSample("A"));
        CHECK_TRUE(manager.hasSample("B"));
        CHECK_FALSE(manager.hasSample("C"));

        manager.setActiveSample("B");
        CHECK_TRUE(manager.hasActiveSample());
        CHECK_EQ(*manager.getActiveSampleName(), std::string("B"));
        CHECK_EQ(static_cast<int>(manager.getActiveSample().Size()), 3);
        });

    runner.runTest("DatasetManager: дубликат имени запрещён при overwrite = false", []() {
        DatasetManager manager;
        manager.addSample(DataSample({ 1.0, 2.0 }, "A"));

        CHECK_THROWS(manager.addSample(DataSample({ 9.0, 9.0 }, "A"), false), DatasetException);
        CHECK_NEAR(manager.getSample("A").GetSelection()[0], 1.0, TEST_EPSILON);
        });

    runner.runTest("DatasetManager: перезапись выборки при overwrite = true", []() {
        DatasetManager manager;
        manager.addSample(DataSample({ 1.0, 2.0 }, "A"));
        manager.addSample(DataSample({ 10.0, 20.0, 30.0 }, "A"), true);

        CHECK_EQ(static_cast<int>(manager.count()), 1);
        CHECK_EQ(static_cast<int>(manager.getSample("A").Size()), 3);
        CHECK_NEAR(manager.getSample("A").GetSelection()[0], 10.0, TEST_EPSILON);
        });

    runner.runTest("DatasetManager: renameSample сохраняет кэш и статус активной выборки", []() {
        DatasetManager manager;
        manager.addSample(DataSample({ 2.0, 4.0, 6.0 }, "OldName"));
        manager.setActiveSample("OldName");
        manager.getSample("OldName").SetCachedStat("Mean", 4.0);

        manager.renameSample("OldName", "NewName");

        CHECK_FALSE(manager.hasSample("OldName"));
        CHECK_TRUE(manager.hasSample("NewName"));
        CHECK_EQ(manager.getSample("NewName").GetName(), std::string("NewName"));

        auto cached = manager.getSample("NewName").GetCachedStat("Mean");
        CHECK_TRUE(cached.has_value());
        CHECK_NEAR(*cached, 4.0, TEST_EPSILON);

        CHECK_TRUE(manager.hasActiveSample());
        CHECK_EQ(*manager.getActiveSampleName(), std::string("NewName"));
        });

    runner.runTest("DatasetManager: getSamples возвращает выборки в заданном порядке", []() {
        DatasetManager manager;
        manager.addSample(DataSample({ 1.0 }, "X"));
        manager.addSample(DataSample({ 2.0 }, "Y"));
        manager.addSample(DataSample({ 3.0 }, "Z"));

        std::vector<std::reference_wrapper<const DataSample>> group = manager.getSamples({ "Z", "X" });
        CHECK_EQ(static_cast<int>(group.size()), 2);
        CHECK_EQ(group[0].get().GetName(), std::string("Z"));
        CHECK_EQ(group[1].get().GetName(), std::string("X"));
        });

    runner.runTest("DatasetManager: удаление выборки не оставляет висячую активную ссылку", []() {
        DatasetManager manager;
        manager.addSample(DataSample({ 1.0 }, "A"));
        manager.addSample(DataSample({ 2.0 }, "B"));
        manager.setActiveSample("A");

        manager.removeSample("A");
        CHECK_FALSE(manager.hasSample("A"));
        CHECK_EQ(static_cast<int>(manager.count()), 1);
        if (manager.hasActiveSample()) {
            CHECK_EQ(*manager.getActiveSampleName(), std::string("B"));
        }

        manager.removeSample("B");
        CHECK_TRUE(manager.empty());
        CHECK_FALSE(manager.hasActiveSample());
        });

    runner.runTest("DatasetManager: clear очищает все выборки и сбрасывает активную", []() {
        DatasetManager manager;
        manager.addSample(DataSample({ 1.0 }, "A"));
        manager.addSample(DataSample({ 2.0 }, "B"));
        manager.setActiveSample("A");

        manager.clear();
        CHECK_TRUE(manager.empty());
        CHECK_EQ(static_cast<int>(manager.count()), 0);
        CHECK_FALSE(manager.hasActiveSample());
        });

    runner.runTest("DatasetManager: поддержка кириллицы в имени выборки", []() {
        DatasetManager manager;
        manager.addSample(DataSample({ 1.5, 2.5 }, "Выборка_1"));
        manager.setActiveSample("Выборка_1");

        CHECK_TRUE(manager.hasSample("Выборка_1"));
        CHECK_EQ(manager.getActiveSample().GetName(), std::string("Выборка_1"));
        });

    runner.runTest("DatasetManager: некорректные имена и несуществующие выборки", []() {
        DatasetManager manager;
        manager.addSample(DataSample({ 1.0 }, "A"));
        manager.addSample(DataSample({ 2.0 }, "B"));

        CHECK_THROWS(manager.addSample(DataSample({ 1.0 }, "")), DatasetException);
        CHECK_THROWS(manager.addSample(DataSample({ 1.0 }, "   \t  ")), DatasetException);
        CHECK_THROWS(manager.renameSample("A", ""), DatasetException);
        CHECK_THROWS(manager.renameSample("A", "B"), DatasetException);
        CHECK_THROWS(manager.renameSample("Ghost", "C"), DatasetException);
        CHECK_THROWS(manager.getSample("Ghost"), DatasetException);
        CHECK_THROWS(manager.setActiveSample("Ghost"), DatasetException);
        CHECK_THROWS(manager.removeSample("Ghost"), DatasetException);
        CHECK_THROWS(manager.getSamples({ "A", "Ghost" }), DatasetException);
        });
}