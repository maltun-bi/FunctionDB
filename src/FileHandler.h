#pragma once
#include "FunctionDB.h"
#include <filesystem>

class FileHandler {
  public:
    static void save(const FunctionDB &db, const std::filesystem::path &path);
    static void load(FunctionDB &db, const std::filesystem::path &path);
    static FunctionDB load(const std::filesystem::path &path);

  private:
    static void loadDataPoints(FunctionDB &db, const std::filesystem::path &path);
    static void loadFunction(FunctionDB &db, const std::filesystem::path &path);
};
