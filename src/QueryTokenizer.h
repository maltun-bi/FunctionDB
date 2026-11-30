#pragma once
#include "QueryToken.h"
#include <cstddef>
#include <string>
#include <vector>

class QueryTokenizer {
  public:
    std::vector<QueryToken> tokenize(std::string &query);

  private:
    std::string query_;
    std::size_t index_;
    std::size_t line_ = 1;
    std::size_t column_ = 1;
    std::vector<QueryToken> tokens_;

    unsigned char currentChar() const;
    bool hasCurrentChar() const;
    void skipWhiteSpace();
    std::string readWord();
    std::string readNumber();
    std::string readComparisonOperator();
    bool isIndexedName(const std::string &word, unsigned char name) const;
    void readToken();

    TokenType wordType(const std::string &word) const;
};