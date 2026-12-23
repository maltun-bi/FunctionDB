#pragma once
#include <cstddef>
#include <string>

#define QUERY_KEYWORDS(X)                                                                          \
    X(Select, "SELECT")                                                                            \
    X(Insert, "INSERT")                                                                            \
    X(Delete, "DELETE")                                                                            \
    X(Register, "REGISTER")                                                                        \
    X(Function, "FUNCTION")                                                                        \
    X(Where, "WHERE")                                                                              \
    X(TopK, "TOPK")                                                                                \
    X(Order, "ORDER")                                                                              \
    X(Id, "ID")                                                                                    \
    X(Desc, "DESC")                                                                                \
    X(Asc, "ASC")                                                                                  \
    X(UpperThreshold, "UPPERTHRESHOLD")                                                            \
    X(LowerThreshold, "LOWERTHRESHOLD")                                                            \
    X(Error, "ERROR")                                                                              \
    X(None, "NONE")                                                                                \
    X(Squared, "SQUARED")                                                                          \
    X(Absolute, "ABSOLUTE")                                                                        \
    X(Score, "SCORE")                                                                              \
    X(InverseOnePlus, "INVERSEONEPLUS")                                                            \
    X(Aggregation, "AGGREGATION")                                                                  \
    X(Maximum, "MAXIMUM")                                                                          \
    X(Minimum, "MINIMUM")                                                                          \
    X(Mean, "MEAN")                                                                                \
    X(Sum, "SUM")                                                                                  \
    X(And, "AND")                                                                                  \
    X(Or, "OR")                                                                                    \
    X(Not, "NOT")

enum class TokenType {
#define DECLARE_TOKEN(name, word) name,
    QUERY_KEYWORDS(DECLARE_TOKEN)
#undef DECLARE_TOKEN

        Identifier,
    Variable,
    Parameter,
    Number,
    ArithmeticOperator,
    ComparisonOperator,
    ParenthesisLeft,
    ParenthesisRight,
    SquareBracketLeft,
    SquareBracketRight,
    CurlyBracketLeft,
    CurlyBracketRight,
    Comma,
    End
};

struct QueryToken {
    std::string word;
    TokenType type;
    std::size_t line;
    std::size_t column;
};