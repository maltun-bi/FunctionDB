#pragma once

#include "Query.h"
#include "SimilarityBuilder.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

struct ExpressionAST;
using ExpressionPtr = std::unique_ptr<ExpressionAST>;

struct NumberLiteralAST {
    double value;
};

struct VariableAST {
    std::size_t index;
};

struct ParameterAST {
    std::size_t index;
};

enum class ArithmeticOperatorAST { Add, Subtract, Multiply, Divide, Power };

struct BinaryExpressionAST {
    ArithmeticOperatorAST operatorType;
    ExpressionPtr left;
    ExpressionPtr right;
};

struct ExpressionAST {
    std::variant<NumberLiteralAST, VariableAST, ParameterAST, BinaryExpressionAST> value;
};

struct NamedFunctionAST {
    std::string name;
    std::vector<double> parameters;
};

struct InlineFunctionAST {
    ExpressionPtr body;
    std::vector<double> parameters;
};

struct FunctionExpressionAST {
    std::variant<NamedFunctionAST, InlineFunctionAST> value;
};

enum class ComparisonOperatorAST { Greater, Less, GreaterOrEqual, LessOrEqual, Equal };

struct PredicateAST;
using PredicatePtr = std::unique_ptr<PredicateAST>;

struct ComparisonAST {
    ExpressionPtr left;
    ComparisonOperatorAST operatorType;
    ExpressionPtr right;
};

struct UnaryPredicateAST {
    PredicatePtr operand;
};

enum class LogicalOperatorAST { And, Or };

struct LogicalPredicateAST {
    LogicalOperatorAST operatorType;
    PredicatePtr left;
    PredicatePtr right;
};

struct PredicateAST {
    std::variant<ComparisonAST, UnaryPredicateAST, LogicalPredicateAST> value;
};

struct SimilarityOptionsAST {
    std::optional<ErrorMetric> errorMetric;
    std::optional<Aggregation> aggregation;
    std::optional<ScoreMapping> scoreMapping;
};

struct TopKAST {
    std::size_t k;
};

struct OrderAST {
    OrderField field;
    Order direction;
};

struct SelectStatementAST {
    std::vector<FunctionExpressionAST> functions;
    std::optional<PredicatePtr> predicate;
    std::optional<TopKAST> topK;
    std::optional<OrderAST> order;
    std::optional<double> upperThreshold;
    std::optional<double> lowerThreshold;
    SimilarityOptionsAST similarityOptions;
};

struct InsertStatementAST {
    std::vector<double> points;
    std::size_t count = 0;
};

struct DeleteStatementAST {
    // std::vector<double> points;
    std::vector<std::size_t> ids;
};

struct RegisterFunctionStatementAST {
    std::string name;
    std::size_t parameterCount = 0;
    ExpressionPtr body;
    SimilarityOptionsAST similarityOptions;
    std::string query;
};

struct QueryAST {
    std::variant<SelectStatementAST, InsertStatementAST, RegisterFunctionStatementAST,
                 DeleteStatementAST>
        statement;
};
