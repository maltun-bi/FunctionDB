#include <gtest/gtest.h>

#include "PredicateBuilder.h"

namespace {

DataPoint pointWithValue(double value) { return DataPoint{{value}, 0}; }

PredicateFunction positiveValue() {
    return [](const DataPoint &point) { return point.values[0] > 0.0; };
}

PredicateFunction evenValue() {
    return [](const DataPoint &point) { return static_cast<int>(point.values[0]) % 2 == 0; };
}

} // namespace

TEST(PredicateBuilder, AllOfReturnsTrueOnlyWhenEveryPredicateMatches) {
    const auto predicate = allOf({positiveValue(), evenValue()});

    EXPECT_TRUE(predicate(pointWithValue(2.0)));
    EXPECT_FALSE(predicate(pointWithValue(3.0)));
    EXPECT_FALSE(predicate(pointWithValue(-2.0)));
}

TEST(PredicateBuilder, AnyOfReturnsTrueWhenAtLeastOnePredicateMatches) {
    const auto predicate = anyOf({positiveValue(), evenValue()});

    EXPECT_TRUE(predicate(pointWithValue(2.0)));
    EXPECT_TRUE(predicate(pointWithValue(3.0)));
    EXPECT_TRUE(predicate(pointWithValue(-2.0)));
    EXPECT_FALSE(predicate(pointWithValue(-3.0)));
}

TEST(PredicateBuilder, NegateInvertsPredicateResult) {
    const auto predicate = negate(positiveValue());

    EXPECT_FALSE(predicate(pointWithValue(1.0)));
    EXPECT_TRUE(predicate(pointWithValue(-1.0)));
}

TEST(PredicateBuilder, AllOfWithNoPredicatesReturnsTrue) {
    const auto predicate = allOf({});

    EXPECT_TRUE(predicate(pointWithValue(1.0)));
}

TEST(PredicateBuilder, AnyOfWithNoPredicatesReturnsFalse) {
    const auto predicate = anyOf({});

    EXPECT_FALSE(predicate(pointWithValue(1.0)));
}
