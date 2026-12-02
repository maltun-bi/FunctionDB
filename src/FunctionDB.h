#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "DataPoint.h"
#include "FunctionTypes.h"
#include "Query.h"

struct RegisteredFunction {
    SimilarityFunction function;
    std::size_t parameterCount;
    bool builtIn;
    std::optional<std::string> registrationQuery;
};

class FunctionDB {
  public:
    FunctionDB(std::size_t dimension) {

        if (dimension == 0) {
            throw std::invalid_argument("Dimension of the Database needs to be at least 1");
        }

        dimension_ = dimension;

        registerBuiltInFunctions();
    }

    std::uint64_t getCounter() const;
    std::size_t getDimension() const;

    void insert(std::vector<double> point);
    void restoreDataPoints(std::vector<DataPoint> points, std::uint64_t counter);
    void deletePoint(std::size_t id);

    const std::vector<DataPoint> &getPointsAll() const;
    std::optional<DataPoint> getPointID(uint64_t id) const;

    void registerFunction(std::string name, SimilarityFunction function, std::size_t parameterCount,
                          std::optional<std::string> query = std::nullopt);

    const RegisteredFunction *findFunction(const std::string &name) const;

    const std::unordered_map<std::string, RegisteredFunction> &getFunctions() const;

    Query search();

    std::optional<std::vector<SearchResult>> executeQuery(std::string queryText);

  private:
    std::uint64_t idCounter_ = 0;
    std::size_t dimension_;
    std::vector<DataPoint> points_;
    std::unordered_map<std::string, RegisteredFunction> functions_;

    void registerBuiltInFunctions();
};
