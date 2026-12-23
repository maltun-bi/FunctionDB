#include <gtest/gtest.h>

#include "ParserError.h"
#include "QueryParser.h"
#include "QueryTokenizer.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace {

QueryAST parseQuery(std::string query, std::size_t dimension = 3) {
    QueryTokenizer tokenizer;
    auto tokens = tokenizer.tokenize(query);
    return QueryParser(dimension, std::move(tokens), query).parse();
}

const ExpressionAST &asExpression(const ExpressionPtr &expression) { return *expression; }

} // namespace

TEST(QueryParser, ParsesFunctionListExpressionsAndSimilarityOptions) {
    QueryAST ast = parseQuery("SELECT {x1 - x0 * x0, -x2} ERROR SQUARED AGGREGATION MEAN "
                              "SCORE INVERSEONEPLUS TOPK 4 UPPERTHRESHOLD 2 LOWERTHRESHOLD -1;");
    const auto &select = std::get<SelectStatementAST>(ast.statement);

    ASSERT_EQ(select.functions.size(), 2);
    ASSERT_TRUE(std::holds_alternative<InlineFunctionAST>(select.functions[0].value));
    ASSERT_TRUE(std::holds_alternative<InlineFunctionAST>(select.functions[1].value));

    const auto &first = std::get<InlineFunctionAST>(select.functions[0].value);
    ASSERT_TRUE(std::holds_alternative<BinaryExpressionAST>(first.body->value));
    const auto &subtract = std::get<BinaryExpressionAST>(first.body->value);
    EXPECT_EQ(subtract.operatorType, ArithmeticOperatorAST::Subtract);
    ASSERT_TRUE(std::holds_alternative<BinaryExpressionAST>(asExpression(subtract.right).value));
    EXPECT_EQ(std::get<BinaryExpressionAST>(subtract.right->value).operatorType,
              ArithmeticOperatorAST::Multiply);

    const auto &second = std::get<InlineFunctionAST>(select.functions[1].value);
    ASSERT_TRUE(std::holds_alternative<BinaryExpressionAST>(second.body->value));
    EXPECT_EQ(std::get<BinaryExpressionAST>(second.body->value).operatorType,
              ArithmeticOperatorAST::Subtract);

    ASSERT_TRUE(select.similarityOptions.errorMetric.has_value());
    EXPECT_EQ(*select.similarityOptions.errorMetric, ErrorMetric::Squared);
    ASSERT_TRUE(select.similarityOptions.aggregation.has_value());
    EXPECT_EQ(*select.similarityOptions.aggregation, Aggregation::Mean);
    ASSERT_TRUE(select.similarityOptions.scoreMapping.has_value());
    EXPECT_EQ(*select.similarityOptions.scoreMapping, ScoreMapping::InverseOnePlus);
    ASSERT_TRUE(select.topK.has_value());
    EXPECT_EQ(select.topK->k, 4);
    EXPECT_EQ(select.upperThreshold, 2.0);
    EXPECT_EQ(select.lowerThreshold, -1.0);
}

TEST(QueryParser, ParsesNamedParametersAndCompoundPredicates) {
    QueryAST ast = parseQuery("SELECT {fit(-2, 3.5), x0} WHERE x0 >= -1 AND NOT (x1 < 0) TOPK 2;");
    const auto &select = std::get<SelectStatementAST>(ast.statement);

    ASSERT_EQ(select.functions.size(), 2);
    ASSERT_TRUE(std::holds_alternative<NamedFunctionAST>(select.functions[0].value));
    const auto &named = std::get<NamedFunctionAST>(select.functions[0].value);
    EXPECT_EQ(named.name, "fit");
    ASSERT_EQ(named.parameters.size(), 2);
    EXPECT_DOUBLE_EQ(named.parameters[0], -2.0);
    EXPECT_DOUBLE_EQ(named.parameters[1], 3.5);

    ASSERT_TRUE(select.predicate.has_value());
    ASSERT_TRUE(std::holds_alternative<LogicalPredicateAST>((*select.predicate)->value));
    const auto &logical = std::get<LogicalPredicateAST>((*select.predicate)->value);
    EXPECT_EQ(logical.operatorType, LogicalOperatorAST::And);
    EXPECT_TRUE(std::holds_alternative<ComparisonAST>(logical.left->value));
    EXPECT_TRUE(std::holds_alternative<UnaryPredicateAST>(logical.right->value));
    ASSERT_TRUE(select.topK.has_value());
    EXPECT_EQ(select.topK->k, 2);
}

TEST(QueryParser, ParsesIndependentOrderModifier) {
    QueryAST ast = parseQuery("SELECT x0 ORDER ID DESC;");
    const auto &select = std::get<SelectStatementAST>(ast.statement);

    ASSERT_TRUE(select.order.has_value());
    EXPECT_EQ(select.order->field, OrderField::Id);
    EXPECT_EQ(select.order->direction, Order::Descending);
    EXPECT_FALSE(select.topK.has_value());

    EXPECT_THROW(parseQuery("SELECT x0 ORDER SCORE;"), ParserError);
    EXPECT_THROW(parseQuery("SELECT x0 TOPK 2 ASC;"), ParserError);
}

TEST(QueryParser, ParsesRegisteredFunctionAndTracksParameters) {
    QueryAST ast = parseQuery("REGISTER FUNCTION p0 * p0 - p1 ERROR ABSOLUTE SCORE INVERSEONEPLUS "
                              "AGGREGATION SUM fit;");
    const auto &registered = std::get<RegisterFunctionStatementAST>(ast.statement);

    EXPECT_EQ(registered.name, "fit");
    EXPECT_EQ(registered.parameterCount, 2);
    ASSERT_TRUE(std::holds_alternative<BinaryExpressionAST>(registered.body->value));
    EXPECT_EQ(std::get<BinaryExpressionAST>(registered.body->value).operatorType,
              ArithmeticOperatorAST::Subtract);
    EXPECT_EQ(registered.similarityOptions.errorMetric, ErrorMetric::Absolute);
    EXPECT_EQ(registered.similarityOptions.scoreMapping, ScoreMapping::InverseOnePlus);
    EXPECT_EQ(registered.similarityOptions.aggregation, Aggregation::Sum);
}

TEST(QueryParser, ParsesInsertAndDeleteAndRejectsInvalidExpressions) {
    QueryAST insertAst = parseQuery("INSERT [1, -2], [3.5, 4];", 2);
    const auto &insert = std::get<InsertStatementAST>(insertAst.statement);
    EXPECT_EQ(insert.count, 2);
    EXPECT_EQ(insert.points, (std::vector<double>{1.0, -2.0, 3.5, 4.0}));

    QueryAST deleteAst = parseQuery("DELETE 2, 5;");
    EXPECT_EQ(std::get<DeleteStatementAST>(deleteAst.statement).ids,
              (std::vector<std::size_t>{2, 5}));

    EXPECT_THROW(parseQuery("SELECT x3;", 3), ParserError);
    EXPECT_THROW(parseQuery("REGISTER FUNCTION p1 fit;"), ParserError);
    EXPECT_THROW(parseQuery("SELECT {x0,};"), ParserError);
}
