#include "QueryExecutor.h"
#include "FunctionDB.h"
#include "PredicateBuilder.h"
#include <cmath>
#include <stdexcept>
#include <utility>
#include <variant>
#include <vector>

std::optional<std::vector<SearchResult>> QueryExecutor::execute() {
    if (std::holds_alternative<SelectStatementAST>(queryAST_.statement)) {
        return executeSelect();
    } else if (std::holds_alternative<InsertStatementAST>(queryAST_.statement)) {
        executeInsert();
    } else if (std::holds_alternative<RegisterFunctionStatementAST>(queryAST_.statement)) {
        executeRegisterFunction();
    } else if (std::holds_alternative<DeleteStatementAST>(queryAST_.statement)) {
        executeDelete();
    }

    return std::nullopt;
}

std::vector<SearchResult> QueryExecutor::executeSelect() {
    const auto &selectAST = std::get<SelectStatementAST>(queryAST_.statement);
    SimilarityBuilder builder;

    for (const auto &selected : selectAST.functions) {
        SimilarityFunction function;
        std::vector<double> parameters;

        if (std::holds_alternative<NamedFunctionAST>(selected.value)) {
            const NamedFunctionAST &named = std::get<NamedFunctionAST>(selected.value);
            const RegisteredFunction *registered = database_.findFunction(named.name);

            if (!registered) {
                throw std::invalid_argument("Unknown function: " + named.name);
            }

            function = registered->function;
            parameters = named.parameters;
        } else {
            const InlineFunctionAST &inlineFunction = std::get<InlineFunctionAST>(selected.value);

            function = buildFunction(inlineFunction.body);
            parameters = inlineFunction.parameters;
        }

        builder.withResidual(
            [function, parameters](const DataPoint &point, const std::vector<double> &) {
                return function(point, parameters);
            });
    }

    SimilarityFunction combined = applySimilarityOptions(selectAST.similarityOptions, builder);
    Query query = database_.search().usingFunction(combined);
    applySelectOptions(query, selectAST);
    return query.execute();
}

void QueryExecutor::executeInsert() {
    const InsertStatementAST &insertAST = std::get<InsertStatementAST>(queryAST_.statement);
    for (std::size_t i = 0; i < insertAST.count; ++i) {
        const auto begin = insertAST.points.begin() + i * database_.getDimension();
        const auto end = begin + database_.getDimension();

        database_.insert(std::vector<double>(begin, end));
    }
}

void QueryExecutor::executeRegisterFunction() {
    const RegisterFunctionStatementAST &registerFuncAST =
        std::get<RegisterFunctionStatementAST>(queryAST_.statement);

    SimilarityBuilder builder;
    builder.withResidual(buildFunction(registerFuncAST.body));

    SimilarityFunction function =
        applySimilarityOptions(registerFuncAST.similarityOptions, builder);

    database_.registerFunction(registerFuncAST.name, std::move(function),
                               registerFuncAST.parameterCount, std::move(registerFuncAST.query));
}

void QueryExecutor::executeDelete() {
    const DeleteStatementAST &deleteAST = std::get<DeleteStatementAST>(queryAST_.statement);

    for (std::size_t id : deleteAST.ids) {
        database_.deletePoint(id);
    }
}

void QueryExecutor::applySelectOptions(Query &query, const SelectStatementAST &selectAST) {
    if (selectAST.upperThreshold) {
        query.upperThreshold(*selectAST.upperThreshold);
    }

    if (selectAST.lowerThreshold) {
        query.lowerThreshold(*selectAST.lowerThreshold);
    }

    if (selectAST.topK) {
        query.topK(selectAST.topK->k);
    }

    if (selectAST.order) {
        query.orderBy(selectAST.order->field, selectAST.order->direction);
    }

    if (selectAST.predicate) {
        query.where(buildPredicate(*selectAST.predicate));
    }
}

SimilarityFunction QueryExecutor::applySimilarityOptions(const SimilarityOptionsAST &options,
                                                         SimilarityBuilder &builder) {
    if (options.aggregation) {
        builder.withAggregation(*(options.aggregation));
    }

    if (options.errorMetric) {
        builder.withErrorMetric(*(options.errorMetric));
    }

    if (options.scoreMapping) {
        builder.withScoreMapping(*(options.scoreMapping));
    }

    return builder.build();
}

SimilarityFunction QueryExecutor::buildFunction(const ExpressionPtr &expressionPtr) {

    if (!expressionPtr) {
        throw std::invalid_argument("Expression is null");
    }

    if (std::holds_alternative<NumberLiteralAST>(expressionPtr->value)) {
        double value = std::get<NumberLiteralAST>(expressionPtr->value).value;
        return [value](const DataPoint &, const std::vector<double> &) { return value; };

    } else if (std::holds_alternative<VariableAST>(expressionPtr->value)) {
        std::size_t index = std::get<VariableAST>(expressionPtr->value).index;
        return [index](const DataPoint &point, const std::vector<double> &) {
            return point.values[index];
        };
    } else if (std::holds_alternative<ParameterAST>(expressionPtr->value)) {
        std::size_t index = std::get<ParameterAST>(expressionPtr->value).index;
        return [index](const DataPoint &, const std::vector<double> &parameters) {
            return parameters[index];
        };
    } else if (std::holds_alternative<BinaryExpressionAST>(expressionPtr->value)) {
        return buildBinaryFunction(std::get<BinaryExpressionAST>(expressionPtr->value));
    }

    throw std::logic_error("Unknown expression AST type");
}

SimilarityFunction
QueryExecutor::buildBinaryFunction(const BinaryExpressionAST &binaryExpressionAST) {
    SimilarityFunction leftFunction = buildFunction(binaryExpressionAST.left);
    SimilarityFunction rightFunction = buildFunction(binaryExpressionAST.right);
    ArithmeticOperatorAST op = binaryExpressionAST.operatorType;

    return [leftFunction = std::move(leftFunction), rightFunction = std::move(rightFunction),
            op](const DataPoint &point, const std::vector<double> &parameters) {
        double lhs = leftFunction(point, parameters);
        double rhs = rightFunction(point, parameters);

        switch (op) {
        case ArithmeticOperatorAST::Add:
            return lhs + rhs;
        case ArithmeticOperatorAST::Subtract:
            return lhs - rhs;
        case ArithmeticOperatorAST::Multiply:
            return lhs * rhs;
        case ArithmeticOperatorAST::Divide:
            return lhs / rhs;
        case ArithmeticOperatorAST::Power:
            return std::pow(lhs, rhs);
        default:
            throw std::logic_error("Unknown arithmetic operator");
        }
    };
}

PredicateFunction QueryExecutor::buildPredicate(const PredicatePtr &predicatePtr) {
    if (std::holds_alternative<LogicalPredicateAST>(predicatePtr->value)) {
        return buildLogical(std::get<LogicalPredicateAST>(predicatePtr->value));
    } else if (std::holds_alternative<UnaryPredicateAST>(predicatePtr->value)) {
        const UnaryPredicateAST &unaryPredicateAST =
            std::get<UnaryPredicateAST>(predicatePtr->value);
        return negate(buildPredicate(unaryPredicateAST.operand));
    } else if (std::holds_alternative<ComparisonAST>(predicatePtr->value)) {
        return buildComparison(std::get<ComparisonAST>(predicatePtr->value));
    }
    throw std::logic_error("Unknown predicate AST type");
}

PredicateFunction QueryExecutor::buildLogical(const LogicalPredicateAST &logicalPredicateAST) {
    switch (logicalPredicateAST.operatorType) {
    case LogicalOperatorAST::And:
        return allOf(
            {buildPredicate(logicalPredicateAST.left), buildPredicate(logicalPredicateAST.right)});
    case LogicalOperatorAST::Or:
        return anyOf(
            {buildPredicate(logicalPredicateAST.left), buildPredicate(logicalPredicateAST.right)});
    default:
        throw std::logic_error("Unknown logical operator in query AST");
    }
}

PredicateFunction QueryExecutor::buildComparison(const ComparisonAST &comparisonAST) {

    SimilarityFunction leftFunction = buildFunction(comparisonAST.left);
    ComparisonOperatorAST compOperatorAST = comparisonAST.operatorType;
    SimilarityFunction rightFunction = buildFunction(comparisonAST.right);

    return [leftFunction = std::move(leftFunction), compOperatorAST,
            rightFunction = std::move(rightFunction)](const DataPoint &point) {
        switch (compOperatorAST) {
        case ComparisonOperatorAST::Equal:
            return leftFunction(point, {}) == rightFunction(point, {});
        case ComparisonOperatorAST::Greater:
            return leftFunction(point, {}) > rightFunction(point, {});

        case ComparisonOperatorAST::GreaterOrEqual:
            return leftFunction(point, {}) >= rightFunction(point, {});

        case ComparisonOperatorAST::Less:
            return leftFunction(point, {}) < rightFunction(point, {});

        case ComparisonOperatorAST::LessOrEqual:
            return leftFunction(point, {}) <= rightFunction(point, {});
        default:
            throw std::logic_error("Unknown comparison operator in query AST");
        }
    };
}
