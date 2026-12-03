#include <gtest/gtest.h>

#include "SimilarityBuilder.h"

#include <stdexcept>
#include <vector>

TEST(SimilarityBuilder, RejectsBuildWithoutResidual) {
    SimilarityBuilder builder;

    try {
        builder.build();
        FAIL();
    } catch (const std::invalid_argument &error) {
        EXPECT_STREQ(error.what(), "No residual function has been set");
    }
}

TEST(SimilarityBuilder, RejectsEmptyResidual) {
    SimilarityBuilder builder;

    try {
        builder.withResidual({});
        FAIL();
    } catch (const std::invalid_argument &error) {
        EXPECT_STREQ(error.what(), "Similarity function is empty");
    }
}

TEST(SimilarityBuilder, UsesRawSumByDefault) {
    SimilarityBuilder builder;
    builder
        .withResidual(
            [](const DataPoint &point, const std::vector<double> &) { return point.values[0]; })
        .withResidual(
            [](const DataPoint &point, const std::vector<double> &) { return point.values[1]; });

    const SimilarityFunction function = builder.build();

    EXPECT_DOUBLE_EQ(function(DataPoint{{2.0, -3.0}, 0}, {}), -1.0);
}

TEST(SimilarityBuilder, SupportsMeanAggregation) {
    SimilarityBuilder builder;
    builder.withErrorMetric(ErrorMetric::Absolute)
        .withAggregation(Aggregation::Mean)
        .withScoreMapping(ScoreMapping::InverseOnePlus)
        .withResidual(
            [](const DataPoint &point, const std::vector<double> &) { return point.values[0]; })
        .withResidual(
            [](const DataPoint &point, const std::vector<double> &) { return point.values[1]; });

    const SimilarityFunction function = builder.build();

    EXPECT_DOUBLE_EQ(function(DataPoint{{2.0, -3.0}, 0}, {}), 1.0 / 3.5);
}

TEST(SimilarityBuilder, SupportsMaximumAggregation) {
    SimilarityBuilder builder;
    builder.withErrorMetric(ErrorMetric::Absolute)
        .withAggregation(Aggregation::Maximum)
        .withScoreMapping(ScoreMapping::InverseOnePlus)
        .withResidual(
            [](const DataPoint &point, const std::vector<double> &) { return point.values[0]; })
        .withResidual(
            [](const DataPoint &point, const std::vector<double> &) { return point.values[1]; });

    const SimilarityFunction function = builder.build();

    EXPECT_DOUBLE_EQ(function(DataPoint{{2.0, -3.0}, 0}, {}), 0.25);
}

TEST(SimilarityBuilder, SupportsSquaredError) {
    SimilarityBuilder builder;
    builder.withErrorMetric(ErrorMetric::Squared)
        .withScoreMapping(ScoreMapping::InverseOnePlus)
        .withResidual(
            [](const DataPoint &point, const std::vector<double> &) { return point.values[0]; })
        .withResidual(
            [](const DataPoint &point, const std::vector<double> &) { return point.values[1]; });

    const SimilarityFunction function = builder.build();

    EXPECT_DOUBLE_EQ(function(DataPoint{{2.0, -3.0}, 0}, {}), 1.0 / 14.0);
}
