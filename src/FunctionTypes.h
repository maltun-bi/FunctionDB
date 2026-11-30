#pragma once

#include "DataPoint.h"
#include <functional>
#include <vector>

using SimilarityFunction = std::function<double(const DataPoint &, const std::vector<double> &)>;
using PredicateFunction = std::function<bool(const DataPoint &)>;

enum class ComparisonOperator { Less, LessEqual, Greater, GreaterEqual };