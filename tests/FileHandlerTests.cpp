#include <gtest/gtest.h>

#include "FileHandler.h"

#include <chrono>
#include <filesystem>
#include <stdexcept>
#include <vector>

namespace {
class TemporaryDatabaseFile {
  public:
    TemporaryDatabaseFile() {
        const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = std::filesystem::temp_directory_path() /
                ("functiondb-test-" + std::to_string(nonce) + ".json");
    }
    ~TemporaryDatabaseFile() {
        std::error_code error;
        std::filesystem::remove(path_, error);
    }
    const std::filesystem::path &path() const { return path_; }

  private:
    std::filesystem::path path_;
};
} // namespace

TEST(FileHandler, SavesAndLoadsPointsAndNextId) {
    TemporaryDatabaseFile file;
    FunctionDB original(2);
    original.insert({1.0, 2.0});
    original.insert({3.0, 4.0});
    original.deletePoint(0);

    FileHandler::save(original, file.path());
    FunctionDB loaded = FileHandler::load(file.path());

    EXPECT_EQ(loaded.getDimension(), 2);
    EXPECT_EQ(loaded.getCounter(), 2);
    ASSERT_EQ(loaded.getPointsAll().size(), 1);
    EXPECT_EQ(loaded.getPointsAll()[0].id, 1);
    EXPECT_EQ(loaded.getPointsAll()[0].values, (std::vector<double>{3.0, 4.0}));
    loaded.insert({5.0, 6.0});
    EXPECT_EQ(loaded.getPointsAll().back().id, 2);
}

TEST(FileHandler, LoadsIntoAnExistingEmptyDatabase) {
    TemporaryDatabaseFile file;
    FunctionDB original(3);
    original.insert({1.0, 2.0, 3.0});
    FileHandler::save(original, file.path());

    FunctionDB loaded(3);
    FileHandler::load(loaded, file.path());

    ASSERT_EQ(loaded.getPointsAll().size(), 1);
    EXPECT_EQ(loaded.getPointsAll()[0].values, (std::vector<double>{1.0, 2.0, 3.0}));
}

TEST(FileHandler, SwitchesToLoadedDatabase) {
    TemporaryDatabaseFile file;
    FunctionDB replacement(3);
    replacement.insert({7.0, 8.0, 9.0});
    FileHandler::save(replacement, file.path());

    FunctionDB active(1);
    active.insert({42.0});
    active = FileHandler::load(file.path());

    EXPECT_EQ(active.getDimension(), 3);
    ASSERT_EQ(active.getPointsAll().size(), 1);
    EXPECT_EQ(active.getPointsAll()[0].values, (std::vector<double>{7.0, 8.0, 9.0}));
}

TEST(FileHandler, RejectsLoadingIntoDatabaseWithDifferentDimension) {
    TemporaryDatabaseFile file;
    FunctionDB original(2);
    FileHandler::save(original, file.path());
    FunctionDB target(3);

    EXPECT_THROW(FileHandler::load(target, file.path()), std::invalid_argument);
    EXPECT_TRUE(target.getPointsAll().empty());
}
