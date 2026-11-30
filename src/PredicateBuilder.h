#pragma once

#include "FunctionTypes.h"
#include <vector>

PredicateFunction allOf(std::vector<PredicateFunction> predicates);
PredicateFunction anyOf(std::vector<PredicateFunction> predicates);
PredicateFunction negate(PredicateFunction predicate);