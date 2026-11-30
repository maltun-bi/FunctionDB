#pragma once

#include <stdexcept>
#include <string>

class ParserError : public std::runtime_error {
  public:
    using std::runtime_error::runtime_error;

    ParserError(const std::string &message, int line, int column)
        : std::runtime_error(message + " at line " + std::to_string(line) + ", column " +
                             std::to_string(column)) {}
};
