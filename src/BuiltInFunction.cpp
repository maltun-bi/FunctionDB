#include "BuiltInFunctions.h"
#include "SimilarityBuilder.h"

#include <numeric>

namespace BuiltInFunctions {

namespace {

SimilarityBuilder createMAEBuilder() {
    SimilarityBuilder builder;
    builder.withErrorMetric(ErrorMetric::Absolute)
        .withAggregation(Aggregation::Mean)
        .withScoreMapping(ScoreMapping::InverseOnePlus);
    return builder;
}

} // namespace

SimilarityFunction createZeroMAE(std::size_t dimension) {
    SimilarityBuilder builder = createMAEBuilder();

    for (std::size_t i = 0; i < dimension; ++i) {
        builder.withResidual(
            [i](const DataPoint &point, const std::vector<double> &) { return point.values[i]; });
    }

    return builder.build();
}

SimilarityFunction createIdentityMAE(std::size_t dimension) {
    SimilarityBuilder builder = createMAEBuilder();

    for (std::size_t i = 0; i < dimension; ++i) {
        builder.withResidual([i](const DataPoint &point, const std::vector<double> &) {
            const double average = std::accumulate(point.values.begin(), point.values.end(), 0.0) /
                                   point.values.size();

            return point.values[i] - average;
        });
    }

    return builder.build();
}

} // namespace BuiltInFunctions