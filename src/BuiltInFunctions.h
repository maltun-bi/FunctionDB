#pragma once

#include "FunctionTypes.h"
#include <cstddef>

namespace BuiltInFunctions {

SimilarityFunction createZeroMAE(std::size_t dimension);
SimilarityFunction createIdentityMAE(std::size_t dimension);

} // namespace BuiltInFunctions