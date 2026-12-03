#include <gtest/gtest.h>

#include "FunctionDB.h"

#include <stdexcept>
#include <vector>

TEST(FunctionDB, InsertsAndRetrievesPointById) {
    FunctionDB database(2);
    database.insert({1.0, 2.0});

    const auto point = database.getPointID(0);

    ASSERT_TRUE(point.has_value());
    EXPECT_EQ(point->id, 0);
    EXPECT_EQ(point->values, (std::vector<double>{1.0, 2.0}));
}

TEST(FunctionDB, RejectTooFewValues) {
    FunctionDB database(2);

    try {
        database.insert({1.0});
        FAIL();
    } catch (const std::invalid_argument &error) {
        EXPECT_STREQ(error.what(), "DataPoint dimension does not match database dimension");
    }
}

TEST(FunctionDB, RejectTooManyValues) {
    FunctionDB database(2);

    try {
        database.insert({1.0, 2.0, 3.0});
        FAIL();
    } catch (const std::invalid_argument &error) {
        EXPECT_STREQ(error.what(), "DataPoint dimension does not match database dimension");
    }
}
