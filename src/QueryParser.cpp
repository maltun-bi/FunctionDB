#include "QueryParser.h"
#include "ParserError.h"
#include "QueryToken.h"
#include "SimilarityBuilder.h"
#include <algorithm>
#include <charconv>
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

const QueryToken &QueryParser::current() const {
    if (currentIndex_ >= tokens_.size()) {
        throw ParserError("Unexpected end of query while expecting a token");
    }
    return tokens_[currentIndex_];
}

const QueryToken &QueryParser::advance() {
    const QueryToken &token = current();
    ++currentIndex_;
    return token;
}

bool QueryParser::match(TokenType type) {
    if (currentIndex_ >= tokens_.size() || current().type != type) {
        return false;
    }

    ++currentIndex_;
    return true;
}

const QueryToken &QueryParser::expect(TokenType type) {
    const QueryToken &token = current();
    if (token.type != type) {
        throw ParserError("Unexpected token '" + token.word + "'", token.line, token.column);
    }

    return advance();
}

QueryAST QueryParser::parse() {

    const QueryToken token = advance();

    switch (token.type) {
    case TokenType::Select:
        parseSelect();
        break;
    case TokenType::Register:
        parseRegister();
        break;
    case TokenType::Insert:
        parseInsert();
        break;
    case TokenType::Delete:
        parseDelete();
        break;
    default:
        throw ParserError("Unexpected token '" + token.word + "'", token.line, token.column);
    }

    return std::move(queryAST_);
}

void QueryParser::parseSelect() {
    SelectStatementAST selectAST;

    const bool isList = match(TokenType::CurlyBracketLeft);

    do {
        selectAST.functions.push_back(parseFunction());
    } while (isList && match(TokenType::Comma));

    if (isList) {
        expect(TokenType::CurlyBracketRight);
    }

    while (current().type != TokenType::End) {
        const QueryToken token = advance();

        if (parseOption(selectAST.similarityOptions, token))
            continue;

        switch (token.type) {
        case TokenType::TopK:
            if (selectAST.topK.has_value()) {
                throw ParserError("TopK modifier specified more than once", token.line,
                                  token.column);
            }
            selectAST.topK = parseTopK();
            break;

        case TokenType::Order:
            if (selectAST.order.has_value()) {
                throw ParserError("Order modifier specified more than once", token.line,
                                  token.column);
            }
            selectAST.order = parseOrder();
            break;

        case TokenType::UpperThreshold:
            if (selectAST.upperThreshold.has_value()) {
                throw ParserError("Upper Threshold modifier specified more than once", token.line,
                                  token.column);
            }
            selectAST.upperThreshold = parseThresholdValue();
            break;
        case TokenType::LowerThreshold:
            if (selectAST.lowerThreshold.has_value()) {
                throw ParserError("Lower Threshold modifier specified more than once", token.line,
                                  token.column);
            }
            selectAST.lowerThreshold = parseThresholdValue();
            break;

        case TokenType::Where:
            if (selectAST.predicate.has_value()) {
                throw ParserError("Where modifier specified more than once", token.line,
                                  token.column);
            }

            selectAST.predicate = parsePredicate();
            break;

        default:
            throw ParserError("Unexpected token '" + token.word + "'", token.line, token.column);
        }
    }

    expect(TokenType::End);
    queryAST_.statement = std::move(selectAST);
}

void QueryParser::parseInsert() {
    InsertStatementAST insertAST;
    insertAST.points = parseDataPoints();
    insertAST.count = insertAST.points.size() / dimension_;
    expect(TokenType::End);

    queryAST_.statement = std::move(insertAST);
}

void QueryParser::parseDelete() {
    DeleteStatementAST deleteAST;

    do {
        QueryToken token = expect(TokenType::Number);
        std::string word = token.word;
        std::size_t value;
        const auto [ptr, ec] = std::from_chars(word.data(), word.data() + word.size(), value);

        if (ec != std::errc{} || ptr != word.data() + word.size()) {
            throw ParserError("Invalid ID '" + word + "'", token.line, token.column);
        }
        deleteAST.ids.push_back(value);
    } while (match(TokenType::Comma));

    expect(TokenType::End);

    queryAST_.statement = std::move(deleteAST);
}

void QueryParser::parseRegister() {
    expect(TokenType::Function);

    RegisterFunctionStatementAST registerAST;
    std::vector<bool> usedParameters;
    registerAST.body = parseExpression(&usedParameters);

    const bool contiguous =
        std::all_of(usedParameters.begin(), usedParameters.end(), [](bool used) { return used; });

    if (!contiguous) {
        throw ParserError("Function parameters must use consecutive indices starting at 'p0'");
    }

    registerAST.parameterCount = usedParameters.size();

    while (current().type != TokenType::Identifier && current().type != TokenType::End) {
        const QueryToken token = advance();

        if (!parseOption(registerAST.similarityOptions, token)) {
            throw ParserError("Unexpected token '" + token.word + "'", token.line, token.column);
        }
    }

    registerAST.name = expect(TokenType::Identifier).word;
    registerAST.query = std::move(query_);

    expect(TokenType::End);

    queryAST_.statement = std::move(registerAST);
}

bool QueryParser::parseOption(SimilarityOptionsAST &options, const QueryToken &token) {
    switch (token.type) {
    case TokenType::Error:
        if (options.errorMetric) {
            throw ParserError("Error metric specified more than once", token.line, token.column);
        }
        options.errorMetric = parseError();
        return true;

    case TokenType::Score:
        if (options.scoreMapping) {
            throw ParserError("Score mapping specified more than once", token.line, token.column);
        }
        options.scoreMapping = parseScore();
        return true;

    case TokenType::Aggregation:
        if (options.aggregation) {
            throw ParserError("Aggregation specified more than once", token.line, token.column);
        }
        options.aggregation = parseAggregation();
        return true;

    default:
        return false;
    }
}

ErrorMetric QueryParser::parseError() {
    const QueryToken token = advance();
    switch (token.type) {
    case TokenType::None:
        return ErrorMetric::None;
    case TokenType::Squared:
        return ErrorMetric::Squared;
    case TokenType::Absolute:
        return ErrorMetric::Absolute;
    default:
        throw ParserError("Invalid error metric'" + token.word + "'", token.line, token.column);
    }
}

ScoreMapping QueryParser::parseScore() {
    const QueryToken token = advance();
    switch (token.type) {
    case TokenType::None:
        return ScoreMapping::None;
    case TokenType::InverseOnePlus:
        return ScoreMapping::InverseOnePlus;
    default:
        throw ParserError("Invalid score metric'" + token.word + "'", token.line, token.column);
    }
}

Aggregation QueryParser::parseAggregation() {
    const QueryToken token = advance();
    switch (token.type) {
    case TokenType::Maximum:
        return Aggregation::Maximum;
    case TokenType::Minimum:
        return Aggregation::Minimum;
    case TokenType::Mean:
        return Aggregation::Mean;
    case TokenType::Sum:
        return Aggregation::Sum;
    default:
        throw ParserError("Invalid aggregation metric'" + token.word + "'", token.line,
                          token.column);
    }
}

TopKAST QueryParser::parseTopK() {
    std::string word = expect(TokenType::Number).word;
    std::size_t value;

    TopKAST topKAST{};

    const auto [ptr, ec] = std::from_chars(word.data(), word.data() + word.size(), value);

    if (ec != std::errc{} || ptr != word.data() + word.size()) {
        throw ParserError("Invalid TopK value '" + word + "'");
    }

    topKAST.k = value;

    return topKAST;
}

OrderAST QueryParser::parseOrder() {
    const QueryToken &field = current();
    OrderField orderField;

    switch (advance().type) {
    case TokenType::Id:
        orderField = OrderField::Id;
        break;
    case TokenType::Score:
        orderField = OrderField::Score;
        break;
    default:
        throw ParserError("Invalid order field '" + field.word + "'", field.line, field.column);
    }

    const QueryToken &direction = current();
    if (match(TokenType::Asc)) {
        return {orderField, Order::Ascending};
    }
    if (match(TokenType::Desc)) {
        return {orderField, Order::Descending};
    }

    throw ParserError("Expected 'ASC' or 'DESC' after order field", direction.line,
                      direction.column);
}

double QueryParser::parseThresholdValue() { return parseNumber(); }

double QueryParser::parseNumber() {
    double sign = 1.0;
    if (current().type == TokenType::ArithmeticOperator && current().word == "-") {
        advance();
        sign = -1.0;
    }

    const QueryToken &number = expect(TokenType::Number);
    return sign * std::stod(number.word);
}

FunctionExpressionAST QueryParser::parseFunction() {

    FunctionExpressionAST functionAST;

    if (current().type == TokenType::Identifier) {
        NamedFunctionAST namedFuncAST;
        namedFuncAST.name = expect(TokenType::Identifier).word;
        if (current().type == TokenType::ParenthesisLeft) {
            namedFuncAST.parameters = parseParameters();
        }
        functionAST.value = std::move(namedFuncAST);
    } else {
        InlineFunctionAST inlineFunctionAST;
        inlineFunctionAST.body = parseExpression(nullptr);
        if (current().type == TokenType::ParenthesisLeft) {
            inlineFunctionAST.parameters = parseParameters();
        }
        functionAST.value = std::move(inlineFunctionAST);
    }

    return functionAST;
}

std::vector<double> QueryParser::parseNumberList(TokenType start, TokenType end) {
    expect(start);

    std::vector<double> values;
    do {
        values.push_back(parseNumber());
    } while (match(TokenType::Comma));

    expect(end);
    return values;
}

std::vector<double> QueryParser::parseDataPoint() {
    std::vector<double> values =
        parseNumberList(TokenType::SquareBracketLeft, TokenType::SquareBracketRight);

    if (values.size() != dimension_) {
        throw ParserError("Data point has " + std::to_string(values.size()) + " values, but " +
                          std::to_string(dimension_) + " were expected");
    }

    return values;
}

std::vector<double> QueryParser::parseDataPoints() {
    std::vector<double> points;

    do {
        auto values = parseDataPoint();
        points.insert(points.end(), values.begin(), values.end());
    } while (match(TokenType::Comma));

    return points;
}

std::vector<double> QueryParser::parseParameters() {
    return parseNumberList(TokenType::ParenthesisLeft, TokenType::ParenthesisRight);
}

std::size_t QueryParser::parseIndex(const QueryToken &token) {

    if (token.type != TokenType::Parameter && token.type != TokenType::Variable) {
        throw ParserError("Cannot get an index from this token", token.line, token.column);
    }

    std::string word = token.word.substr(1, token.word.size() - 1);
    std::size_t value;
    const auto [ptr, ec] = std::from_chars(word.data(), word.data() + word.size(), value);

    if (ec != std::errc{} || ptr != word.data() + word.size() ||
        (token.type == TokenType::Variable && value > dimension_ - 1)) {
        throw ParserError("Invalid index '" + word + "'", token.line, token.column);
    }

    return value;
}

PredicatePtr QueryParser::parsePredicate() { return parseOr(); }

PredicatePtr QueryParser::parseOr() {
    PredicatePtr left = parseAnd();

    while (match(TokenType::Or)) {
        PredicatePtr right = parseAnd();
        left = std::make_unique<PredicateAST>(PredicateAST{
            LogicalPredicateAST{LogicalOperatorAST::Or, std::move(left), std::move(right)}});
    }

    return left;
}

PredicatePtr QueryParser::parseAnd() {
    PredicatePtr left = parseUnary();

    while (match(TokenType::And)) {
        PredicatePtr right = parseUnary();
        left = std::make_unique<PredicateAST>(PredicateAST{
            LogicalPredicateAST{LogicalOperatorAST::And, std::move(left), std::move(right)}});
    }

    return left;
}

PredicatePtr QueryParser::parseUnary() {
    if (match(TokenType::Not)) {
        PredicatePtr operand = parseUnary();
        return std::make_unique<PredicateAST>(PredicateAST{UnaryPredicateAST{std::move(operand)}});
    }

    if (match(TokenType::ParenthesisLeft)) {
        PredicatePtr predicate = parsePredicate();
        expect(TokenType::ParenthesisRight);
        return predicate;
    }

    return parseComparison();
}

PredicatePtr QueryParser::parseComparison() {
    auto left = parseExpression(nullptr);

    const auto &token = expect(TokenType::ComparisonOperator);
    ComparisonOperatorAST op;

    if (token.word == ">")
        op = ComparisonOperatorAST::Greater;
    else if (token.word == "<")
        op = ComparisonOperatorAST::Less;
    else if (token.word == ">=")
        op = ComparisonOperatorAST::GreaterOrEqual;
    else if (token.word == "<=")
        op = ComparisonOperatorAST::LessOrEqual;
    else if (token.word == "==")
        op = ComparisonOperatorAST::Equal;
    else
        throw ParserError("Unknown comparison operator '" + token.word + "'", token.line,
                          token.column);

    auto right = parseExpression(nullptr);

    return std::make_unique<PredicateAST>(
        PredicateAST{ComparisonAST{std::move(left), op, std::move(right)}});
}

ExpressionPtr QueryParser::parsePrimary(std::vector<bool> *usedParameters) {

    if (current().type == TokenType::ArithmeticOperator && current().word == "-") {
        advance();

        ExpressionPtr zero = std::make_unique<ExpressionAST>();
        zero->value = NumberLiteralAST{0.0};

        ExpressionPtr operand = parsePrimary(usedParameters);

        ExpressionPtr expression = std::make_unique<ExpressionAST>();
        expression->value = BinaryExpressionAST{ArithmeticOperatorAST::Subtract, std::move(zero),
                                                std::move(operand)};
        return expression;
    }

    switch (current().type) {
    case TokenType::Variable: {
        ExpressionPtr expression = std::make_unique<ExpressionAST>();
        const QueryToken token = advance();
        expression->value = VariableAST{parseIndex(token)};
        return expression;
    }
    case TokenType::Parameter: {
        if (usedParameters == nullptr) {
            throw ParserError("Parameters are only allowed in registered functions");
        }

        ExpressionPtr expression = std::make_unique<ExpressionAST>();
        const QueryToken token = advance();
        std::size_t parameterIndex = parseIndex(token);

        if (parameterIndex >= usedParameters->size()) {
            usedParameters->resize(parameterIndex + 1, false);
        }
        (*usedParameters)[parameterIndex] = true;

        expression->value = ParameterAST{parameterIndex};
        return expression;
    }
    case TokenType::Number: {
        ExpressionPtr expression = std::make_unique<ExpressionAST>();
        const QueryToken token = advance();
        expression->value = NumberLiteralAST{std::stod(token.word)};
        return expression;
    }
    case TokenType::ParenthesisLeft: {
        advance();
        auto expression = parseExpression(usedParameters);
        expect(TokenType::ParenthesisRight);
        return expression;
    }
    default: {
        throw ParserError("Expected a number, variable, parameter, or '(' but found '" +
                              current().word + "'",
                          current().line, current().column);
    }
    }
}

ExpressionPtr QueryParser::parseExponent(std::vector<bool> *usedParameters) {
    ExpressionPtr left = parsePrimary(usedParameters);

    while (current().type == TokenType::ArithmeticOperator && (current().word == "^")) {

        ArithmeticOperatorAST op = ArithmeticOperatorAST::Power;

        advance();
        ExpressionPtr right = parseExponent(usedParameters);
        ExpressionPtr expression = std::make_unique<ExpressionAST>();
        expression->value = BinaryExpressionAST{op, std::move(left), std::move(right)};
        left = std::move(expression);
    }

    return left;
}

ExpressionPtr QueryParser::parseProduct(std::vector<bool> *usedParameters) {
    ExpressionPtr left = parseExponent(usedParameters);

    while (current().type == TokenType::ArithmeticOperator &&
           (current().word == "*" || current().word == "/")) {

        ArithmeticOperatorAST op =
            current().word == "*" ? ArithmeticOperatorAST::Multiply : ArithmeticOperatorAST::Divide;

        advance();
        ExpressionPtr right = parseExponent(usedParameters);
        ExpressionPtr expression = std::make_unique<ExpressionAST>();
        expression->value = BinaryExpressionAST{op, std::move(left), std::move(right)};
        left = std::move(expression);
    }

    return left;
}

ExpressionPtr QueryParser::parseExpression(std::vector<bool> *usedParameters) {
    ExpressionPtr left = parseProduct(usedParameters);

    while (current().type == TokenType::ArithmeticOperator &&
           (current().word == "+" || current().word == "-")) {

        ArithmeticOperatorAST op =
            current().word == "+" ? ArithmeticOperatorAST::Add : ArithmeticOperatorAST::Subtract;

        advance();
        ExpressionPtr right = parseProduct(usedParameters);
        ExpressionPtr expression = std::make_unique<ExpressionAST>();
        expression->value = BinaryExpressionAST{op, std::move(left), std::move(right)};
        left = std::move(expression);
    }

    return left;
}
