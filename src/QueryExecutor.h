#pragma once

#include "FunctionDB.h"
#include "QueryAST.h"

#include <optional>
#include <utility>
#include <vector>

class QueryExecutor {

  public:
    QueryExecutor(QueryAST queryAST, FunctionDB &database)
        : queryAST_(std::move(queryAST)), database_(database) {}

    std::optional<std::vector<SearchResult>> execute();

  private:
    QueryAST queryAST_;
    FunctionDB &database_;

    std::vector<SearchResult> executeSelect();
    void executeInsert();
    void executeRegisterFunction();
    void executeDelete();

    void applySelectOptions(Query &query, const SelectStatementAST &selectAST);
    SimilarityFunction applySimilarityOptions(const SimilarityOptionsAST &options,
                                              SimilarityBuilder &builder);

    SimilarityFunction buildFunction(const ExpressionPtr &expressionPtr);
    SimilarityFunction buildBinaryFunction(const BinaryExpressionAST &binary);

    PredicateFunction buildPredicate(const PredicatePtr &predicatePtr);
    PredicateFunction buildLogical(const LogicalPredicateAST &logicalPredicateAST);
    PredicateFunction buildComparison(const ComparisonAST &comparisonAST);
};
