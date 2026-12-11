cmake_minimum_required(VERSION 3.25)

project(FunctionDB
    VERSION 0.1.0
    DESCRIPTION "Experimental database for function-based similarity search"
    LANGUAGES CXX
)

option(FUNCTIONDB_BUILD_TESTS "Build FunctionDB tests" OFF)
option(FUNCTIONDB_BUILD_PYTHON "Build Python bindings" OFF)

add_library(FunctionDB
    src/FunctionDB.cpp
    src/Query.cpp
    src/QueryParser.cpp
    src/SimilarityBuilder.cpp
    src/BuiltInFunction.cpp
    src/QueryTokenizer.cpp
    src/PredicateBuilder.cpp
    src/QueryExecutor.cpp
    src/FileHandler.cpp

    src/FunctionDB.h
    src/Query.h
    src/SimilarityBuilder.h
    src/BuiltInFunctions.h
    src/FunctionTypes.h
    src/ParserError.h
    src/DataPoint.h
    src/PredicateBuilder.h
    src/QueryTokenizer.h
    src/QueryToken.h
    src/QueryParser.h
    src/QueryAST.h
    src/QueryExecutor.h
    src/FileHandler.h
)
add_library(FunctionDB::FunctionDB ALIAS FunctionDB)

target_compile_features(FunctionDB PUBLIC cxx_std_20)

target_include_directories(FunctionDB
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/src>
        $<INSTALL_INTERFACE:include>
)

add_executable(FunctionDBApp src/main.cpp)
find_package(nlohmann_json CONFIG REQUIRED)
target_link_libraries(FunctionDB PUBLIC nlohmann_json::nlohmann_json)
target_link_libraries(FunctionDBApp PRIVATE FunctionDB::FunctionDB)

if(FUNCTIONDB_BUILD_PYTHON)
    find_package(pybind11 CONFIG REQUIRED)

    pybind11_add_module(functiondb
        bindings/python/module.cpp
    )

    target_link_libraries(functiondb PRIVATE FunctionDB::FunctionDB)
endif()

if(FUNCTIONDB_BUILD_TESTS)
    enable_testing()

    find_package(GTest CONFIG REQUIRED)

    add_executable(FunctionDBTests
        tests/FileHandlerTests.cpp
        tests/FunctionDBTests.cpp
        tests/FunctionRegistryTests.cpp
        tests/PredicateBuilderTests.cpp
        tests/SimilarityBuilderTests.cpp
        tests/QueryTests.cpp
        tests/QueryParserTests.cpp
    )

    target_link_libraries(FunctionDBTests
        PRIVATE
            FunctionDB::FunctionDB
            GTest::gtest_main
    )

    include(GoogleTest)
    gtest_discover_tests(FunctionDBTests)
endif()
