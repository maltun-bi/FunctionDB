#pragma once

#include "DataPoint.h"
#include "FunctionTypes.h"

#include <cstddef>
#include <limits>
#include <optional>
#include <string>
#include <vector>

class FunctionDB;

enum class Order { Ascending, Descending };
enum class OrderField { Id, Score };

class SearchResult {
  public:
    const DataPoint &point() const;
    double score() const;

  private:
    SearchResult(DataPoint point, double score) : point_(point), score_(score) {}

    DataPoint point_;
    double score_;

    friend class Query;
};

class Query {
  public:
    explicit Query(FunctionDB &database) : database_(database) {}

    Query &usingFunction(std::string functionName);
    Query &usingFunction(SimilarityFunction function);
    Query &upperThreshold(double value);
    Query &lowerThreshold(double value);
    Query &topK(std::size_t count);
    Query &orderBy(OrderField field, Order order);
    Query &withParameters(std::vector<double> parameters);
    Query &where(PredicateFunction predicate);

    std::vector<SearchResult> execute();

  private:
    FunctionDB &database_;
    std::optional<SimilarityFunction> function_;
    std::optional<PredicateFunction> predicate_;
    std::vector<double> parameters_;
    std::string functionName_;
    double upperThreshold_ = std::numeric_limits<double>::max();
    double lowerThreshold_ = std::numeric_limits<double>::lowest();
    std::optional<std::size_t> topK_;
    Order order_ = Order::Ascending;
    std::optional<OrderField> orderField_;
    std::size_t functionSelectionCount_ = 0;

    void validateQuery() const;
};