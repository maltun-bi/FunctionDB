#include "QueryTokenizer.h"
#include <cctype>
#include <stdexcept>
#include <unordered_map>
#include <utility>

unsigned char QueryTokenizer::currentChar() const {
    return static_cast<unsigned char>(query_[index_]);
}
bool QueryTokenizer::hasCurrentChar() const { return index_ < query_.size(); }
void QueryTokenizer::skipWhiteSpace() {
    while (hasCurrentChar()) {

        if (currentChar() == '\n') {
            column_ = 1;
            ++line_;
            ++index_;
        } else if (std::isspace(currentChar())) {
            ++column_;
            ++index_;
        } else {
            break;
        }
    }
}

std::string QueryTokenizer::readWord() {
    std::size_t start = index_;

    while (hasCurrentChar() && (std::isalnum(currentChar()) || currentChar() == '_')) {
        ++index_;
        ++column_;
    }

    return query_.substr(start, index_ - start);
}

std::string QueryTokenizer::readNumber() {
    const std::size_t start = index_;

    while (hasCurrentChar() && std::isdigit(currentChar())) {
        ++index_;
        ++column_;
    }

    if (hasCurrentChar() && currentChar() == '.') {
        ++index_;
        ++column_;

        while (hasCurrentChar() && std::isdigit(currentChar())) {
            ++index_;
            ++column_;
        }
    }

    return query_.substr(start, index_ - start);
}

std::string QueryTokenizer::readComparisonOperator() {
    const std::size_t start = index_;
    const unsigned char first = currentChar();

    ++index_;
    ++column_;

    if (hasCurrentChar() && currentChar() == '=') {
        ++index_;
        ++column_;
    } else if (first == '=') {
        throw std::invalid_argument("Expected '==' as comparison operator.");
    }

    return query_.substr(start, index_ - start);
}

bool QueryTokenizer::isIndexedName(const std::string &word, unsigned char name) const {
    if (word.size() < 2 || word[0] != name) {
        return false;
    }

    for (std::size_t index = 1; index < word.size(); ++index) {
        if (!std::isdigit(static_cast<unsigned char>(word[index]))) {
            return false;
        }
    }

    return true;
}

TokenType QueryTokenizer::wordType(const std::string &word) const {
    static const std::unordered_map<std::string, TokenType> keywords{
#define MAKE_KEYWORD(name, word) {word, TokenType::name},
        QUERY_KEYWORDS(MAKE_KEYWORD)
#undef MAKE_KEYWORD
    };

    std::string normalized = word;
    for (char &c : normalized) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    const auto it = keywords.find(normalized);

    if (it != keywords.end()) {
        return it->second;
    }

    if (isIndexedName(word, 'x')) {
        return TokenType::Variable;
    } else if (isIndexedName(word, 'p')) {
        return TokenType::Parameter;
    }

    return TokenType::Identifier;
}

void QueryTokenizer::readToken() {
    skipWhiteSpace();

    const size_t line = line_;
    const size_t column = column_;

    if (!hasCurrentChar()) {
        return;
    }

    std::string word;
    TokenType type;
    const char current = currentChar();

    if (std::isalpha(current) || current == '_') {
        word = readWord();
        type = wordType(word);
        if (type != TokenType::Identifier && type != TokenType::Variable &&
            type != TokenType::Parameter) {
            for (char &c : word) {
                c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            }
        }
    } else if (std::isdigit(current)) {
        word = readNumber();
        type = TokenType::Number;
    } else if (current == '+' || current == '-' || current == '*' || current == '/' ||
               current == '^') {
        word = current;
        ++index_;
        ++column_;
        type = TokenType::ArithmeticOperator;
    } else if (current == '<' || current == '>' || current == '=') {
        word = readComparisonOperator();
        type = TokenType::ComparisonOperator;
    } else if (current == '(') {
        word = current;
        ++index_;
        ++column_;
        type = TokenType::ParenthesisLeft;
    } else if (current == ')') {
        word = current;
        ++index_;
        ++column_;
        type = TokenType::ParenthesisRight;
    } else if (current == '[') {
        word = current;
        ++index_;
        ++column_;
        type = TokenType::SquareBracketLeft;
    } else if (current == ']') {
        word = current;
        ++index_;
        ++column_;
        type = TokenType::SquareBracketRight;
    } else if (current == '{') {
        word = current;
        ++index_;
        ++column_;
        type = TokenType::CurlyBracketLeft;
    } else if (current == '}') {
        word = current;
        ++index_;
        ++column_;
        type = TokenType::CurlyBracketRight;
    } else if (current == ',') {
        word = current;
        ++index_;
        ++column_;
        type = TokenType::Comma;
    } else if (current == ';') {
        word = current;
        ++index_;
        ++column_;
        type = TokenType::End;
    } else {
        throw std::invalid_argument(std::string("Unexpected character '") + current + "'.");
    }

    tokens_.push_back({std::move(word), type, line, column});
}

std::vector<QueryToken> QueryTokenizer::tokenize(std::string &query) {
    query_ = query;
    index_ = 0;
    line_ = 1;
    column_ = 1;
    tokens_.clear();

    while (hasCurrentChar()) {
        readToken();
    }

    return tokens_;
}
