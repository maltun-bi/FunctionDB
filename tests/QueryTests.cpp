#include <gtest/gtest.h>

#include "FunctionDB.h"
#include "SimilarityBuilder.h"

#include <cmath>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

TEST(Query, ZeroMAEReturnsPerfectScoreForZeroPoint) {
    FunctionDB database(3);
    database.insert({0.0, 0.0, 0.0});

    const auto results = database.search().usingFunction("zeroMAE").execute();

    ASSERT_EQ(results.size(), 1);
    EXPECT_DOUBLE_EQ(results[0].score(), 1.0);
}

TEST(Query, ZeroMAEReturnsLowerScoreForNonZeroPoint) {
    FunctionDB database(3);
    database.insert({1.0, 0.0, 0.0});

    const auto results = database.search().usingFunction("zeroMAE").execute();

    ASSERT_EQ(results.size(), 1);
    EXPECT_DOUBLE_EQ(results[0].score(), 0.75);
}

TEST(Query, IdentityMAEReturnsPerfectScoreForEqualValues) {
    FunctionDB database(3);
    database.insert({4.0, 4.0, 4.0});

    const auto results = database.search().usingFunction("identityMAE").execute();

    ASSERT_EQ(results.size(), 1);
    EXPECT_DOUBLE_EQ(results[0].score(), 1.0);
}

TEST(Query, ExecutesRegisteredFunction) {
    FunctionDB database(2);
    database.insert({2.0, 4.0});

    SimilarityBuilder builder;
    builder.withScoreMapping(ScoreMapping::InverseOnePlus)
        .withResidual([](const DataPoint &point, const std::vector<double> &) {
            return point.values[1] - point.values[0] * point.values[0];
        });

    database.registerFunction("quadraticFunction", builder.build(), 0);

    const auto results = database.search().usingFunction("quadraticFunction").execute();

    ASSERT_EQ(results.size(), 1);
    EXPECT_DOUBLE_EQ(results[0].score(), 1.0);
}

TEST(Query, ExecutesParameterizedFunction) {
    FunctionDB database(1);
    database.insert({3.0});

    database.registerFunction(
        "power",
        [](const DataPoint &point, const std::vector<double> &parameters) {
            return std::pow(point.values[0], parameters.at(0));
        },
        1);

    const auto results = database.search().usingFunction("power").withParameters({2.0}).execute();

    ASSERT_EQ(results.size(), 1);
    EXPECT_DOUBLE_EQ(results[0].score(), 9.0);
}

TEST(Query, RejectsMissingFunctionName) {
    FunctionDB database(2);

    try {
        database.search().execute();
        FAIL();
    } catch (const std::invalid_argument &error) {
        EXPECT_STREQ(error.what(), "No similarity function selected");
    }
}

TEST(Query, RejectsUnknownFunctionName) {
    FunctionDB database(2);

    try {
        database.search().usingFunction("doesNotExist").execute();
        FAIL();
    } catch (const std::invalid_argument &error) {
        EXPECT_STREQ(error.what(), "Unknown similarity function");
    }
}

TEST(Query, RejectsTopKEqualToZero) {
    FunctionDB database(2);

    try {
        database.search().usingFunction("zeroMAE").topK(0).execute();
        FAIL();
    } catch (const std::invalid_argument &error) {
        EXPECT_STREQ(error.what(), "topK must be greater than zero");
    }
}

TEST(Query, OrderSortsByScoreWithoutTopK) {
    FunctionDB database(1);
    database.insert({3.0});
    database.insert({1.0});
    database.insert({2.0});

    const auto ascending = database.executeQuery("SELECT x0 ORDER SCORE ASC;");
    ASSERT_TRUE(ascending.has_value());
    ASSERT_EQ(ascending->size(), 3);
    EXPECT_DOUBLE_EQ((*ascending)[0].score(), 1.0);
    EXPECT_DOUBLE_EQ((*ascending)[1].score(), 2.0);

    const auto descending = database.executeQuery("SELECT x0 ORDER SCORE DESC;");
    ASSERT_TRUE(descending.has_value());
    ASSERT_EQ(descending->size(), 3);
    EXPECT_DOUBLE_EQ((*descending)[0].score(), 3.0);
    EXPECT_DOUBLE_EQ((*descending)[1].score(), 2.0);
}

TEST(Query, OrderSortsByIdAndCanBeCombinedWithTopK) {
    FunctionDB database(1);
    database.insert({30.0});
    database.insert({10.0});
    database.insert({20.0});

    const auto ascending = database.executeQuery("SELECT x0 ORDER ID ASC;");
    ASSERT_TRUE(ascending.has_value());
    ASSERT_EQ(ascending->size(), 3);
    EXPECT_EQ((*ascending)[0].point().id, 0);
    EXPECT_EQ((*ascending)[1].point().id, 1);
    EXPECT_EQ((*ascending)[2].point().id, 2);

    const auto descending = database.executeQuery("SELECT x0 TOPK 2 ORDER ID DESC;");
    ASSERT_TRUE(descending.has_value());
    ASSERT_EQ(descending->size(), 2);
    EXPECT_EQ((*descending)[0].point().id, 2);
    EXPECT_EQ((*descending)[1].point().id, 1);
}

TEST(Query, RejectsNonFiniteThreshold) {
    FunctionDB database(2);

    try {
        database.search()
            .usingFunction("zeroMAE")
            .upperThreshold(std::numeric_limits<double>::quiet_NaN())
            .execute();
        FAIL();
    } catch (const std::invalid_argument &error) {
        EXPECT_STREQ(error.what(), "Upper Threshold must be finite");
    }
}

TEST(Query, RejectsMultipleFunctionSelections) {
    FunctionDB database(2);

    try {
        database.search().usingFunction("zeroMAE").usingFunction("identityMAE").execute();
        FAIL();
    } catch (const std::invalid_argument &error) {
        EXPECT_STREQ(error.what(), "Multiple similarity functions selected");
    }
}

TEST(Query, RejectsMultipleFunctionSelectionTypes) {
    FunctionDB database(2);
    SimilarityFunction function = [](const DataPoint &, const std::vector<double> &) {
        return 1.0;
    };

    try {
        database.search().usingFunction("zeroMAE").usingFunction(function).execute();
        FAIL();
    } catch (const std::invalid_argument &error) {
        EXPECT_STREQ(error.what(), "Multiple similarity functions selected");
    }
}

TEST(Query, ExecutesDirectSimilarityFunction) {
    FunctionDB database(2);
    database.insert({1.0, 2.0});

    SimilarityFunction function = [](const DataPoint &point, const std::vector<double> &) {
        return point.values[1];
    };
    const auto results = database.search().usingFunction(function).execute();

    ASSERT_EQ(results.size(), 1);
    EXPECT_DOUBLE_EQ(results[0].score(), 2.0);
}

TEST(Query, FiltersResultsWithPredicate) {
    FunctionDB database(1);
    database.insert({-1.0});
    database.insert({2.0});

    const auto results = database.search()
                             .usingFunction("zeroMAE")
                             .where([](const DataPoint &point) { return point.values[0] > 0.0; })
                             .execute();

    ASSERT_EQ(results.size(), 1);
    EXPECT_DOUBLE_EQ(results[0].point().values[0], 2.0);
}

TEST(Query, RejectsParametersForDirectSimilarityFunction) {
    FunctionDB database(2);
    SimilarityFunction function = [](const DataPoint &, const std::vector<double> &) {
        return 1.0;
    };

    try {
        database.search().usingFunction(function).withParameters({1.0}).execute();
        FAIL();
    } catch (const std::invalid_argument &error) {
        EXPECT_STREQ(error.what(), "Direct similarity functions do not accept parameters");
    }
}

TEST(Query, RejectsWrongNumberOfParameters) {
    FunctionDB database(2);

    try {
        database.search().usingFunction("zeroMAE").withParameters({1.0}).execute();
        FAIL();
    } catch (const std::invalid_argument &error) {
        EXPECT_STREQ(error.what(), "Invalid number of parameters (Expected: 0)");
    }
}
