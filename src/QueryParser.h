#pragma once

#include "QueryAST.h"
#include "QueryToken.h"
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

class QueryParser {
  public:
    QueryParser(std::size_t dimension, std::vector<QueryToken> tokens, std::string query)
        : dimension_(dimension), tokens_(std::move(tokens)), query_(std::move(query)) {}

    QueryAST parse();

  private:
    QueryAST queryAST_;
    std::vector<QueryToken> tokens_;
    std::string query_;
    std::size_t dimension_;
    std::size_t currentIndex_ = 0;

    const QueryToken &current() const;
    const QueryToken &advance();
    bool match(TokenType type);
    const QueryToken &expect(TokenType type);

    void parseSelect();
    void parseInsert();
    void parseDelete();
    void parseRegister();

    bool parseOption(SimilarityOptionsAST &options, const QueryToken &token);
    ErrorMetric parseError();
    ScoreMapping parseScore();
    Aggregation parseAggregation();

    TopKAST parseTopK();
    OrderAST parseOrder();
    double parseThresholdValue();

    double parseNumber();
    FunctionExpressionAST parseFunction();

    std::vector<double> parseNumberList(TokenType start, TokenType end);
    std::vector<double> parseDataPoint();
    std::vector<double> parseDataPoints();
    std::vector<double> parseParameters();

    std::size_t parseIndex(const QueryToken &token);

    PredicatePtr parsePredicate();
    PredicatePtr parseOr();
    PredicatePtr parseAnd();
    PredicatePtr parseUnary();
    PredicatePtr parseComparison();

    ExpressionPtr parseExponent(std::vector<bool> *usedParameters);
    ExpressionPtr parseProduct(std::vector<bool> *usedParameters);
    ExpressionPtr parsePrimary(std::vector<bool> *usedParameters);
    ExpressionPtr parseExpression(std::vector<bool> *usedParameters);
};
