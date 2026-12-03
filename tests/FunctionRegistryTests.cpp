#include <gtest/gtest.h>

#include "FunctionDB.h"

#include <stdexcept>
#include <vector>

TEST(FunctionRegistry, RejectsEmptyFunctionName) {
    FunctionDB database(2);

    try {
        database.registerFunction(
            "", [](const DataPoint &, const std::vector<double> &) { return 1.0; }, 0);
        FAIL();
    } catch (const std::invalid_argument &error) {
        EXPECT_STREQ(error.what(), "Function name must not be empty");
    }
}

TEST(FunctionRegistry, RejectsEmptySimilarityFunction) {
    FunctionDB database(2);
    SimilarityFunction function;

    try {
        database.registerFunction("emptyFunction", function, 0);
        FAIL();
    } catch (const std::invalid_argument &error) {
        EXPECT_STREQ(error.what(), "Similarity function must not be empty");
    }
}

TEST(FunctionRegistry, RejectsDuplicateFunctionName) {
    FunctionDB database(2);

    try {
        database.registerFunction(
            "zeroMAE", [](const DataPoint &, const std::vector<double> &) { return 1.0; }, 0);
        FAIL();
    } catch (const std::invalid_argument &error) {
        EXPECT_STREQ(error.what(), "A function with this name is already registered");
    }
}

TEST(FunctionRegistry, RegistersCustomFunction) {
    FunctionDB database(2);
    SimilarityFunction function = [](const DataPoint &, const std::vector<double> &) {
        return 1.0;
    };

    database.registerFunction("customFunction", function, 0);

    const auto *registered = database.findFunction("customFunction");
    ASSERT_NE(registered, nullptr);
    EXPECT_EQ(registered->parameterCount, 0);
    EXPECT_FALSE(registered->builtIn);
    EXPECT_DOUBLE_EQ(registered->function(DataPoint{{}, 0}, {}), 1.0);
}
