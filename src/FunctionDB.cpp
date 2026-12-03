#include "FunctionDB.h"
#include "BuiltInFunctions.h"
#include "Query.h"
#include "QueryExecutor.h"
#include "QueryParser.h"
#include "QueryTokenizer.h"
#include <algorithm>
#include <stdexcept>
#include <unordered_set>
#include <utility>

std::uint64_t FunctionDB::getCounter() const { return idCounter_; }

std::size_t FunctionDB::getDimension() const { return dimension_; }

void FunctionDB::insert(std::vector<double> point) {

    if (point.size() != dimension_) {
        throw std::invalid_argument("DataPoint dimension does not match database dimension");
    }

    points_.push_back({point, idCounter_++});
}

void FunctionDB::restoreDataPoints(std::vector<DataPoint> points, std::uint64_t counter) {
    if (idCounter_ != 0 || !points_.empty()) {
        throw std::invalid_argument("Data points can only be restored into an empty FunctionDB");
    }

    std::unordered_set<std::uint64_t> ids;
    for (const DataPoint &point : points) {
        if (point.values.size() != dimension_) {
            throw std::invalid_argument("DataPoint dimension does not match database dimension");
        }
        if (point.id >= counter || !ids.insert(point.id).second) {
            throw std::invalid_argument("Invalid or duplicate DataPoint ID");
        }
    }

    points_ = std::move(points);
    idCounter_ = counter;
}

void FunctionDB::deletePoint(std::size_t id) {
    const auto it = std::find_if(points_.begin(), points_.end(),
                                 [id](const DataPoint &point) { return point.id == id; });

    if (it == points_.end()) {
        return;
    }

    points_.erase(it);
}

const std::vector<DataPoint> &FunctionDB::getPointsAll() const { return points_; }

std::optional<DataPoint> FunctionDB::getPointID(uint64_t id) const {
    for (const DataPoint &point : points_) {
        if (id == point.id)
            return point;
    }
    return std::nullopt;
}

void FunctionDB::registerFunction(std::string name, SimilarityFunction function,
                                  std::size_t parameterCount, std::optional<std::string> query) {
    if (name.empty()) {
        throw std::invalid_argument("Function name must not be empty");
    }

    if (!function) {
        throw std::invalid_argument("Similarity function must not be empty");
    }

    auto [_, inserted] = functions_.emplace(
        name, RegisteredFunction{std::move(function), parameterCount, false, std::move(query)});

    if (!inserted) {
        throw std::invalid_argument("A function with this name is already registered");
    }
}

const RegisteredFunction *FunctionDB::findFunction(const std::string &name) const {
    const auto iterator = functions_.find(name);
    if (iterator == functions_.end()) {
        return nullptr;
    }

    return &iterator->second;
}

const std::unordered_map<std::string, RegisteredFunction> &FunctionDB::getFunctions() const {
    return functions_;
}

Query FunctionDB::search() { return Query(*this); }

std::optional<std::vector<SearchResult>> FunctionDB::executeQuery(std::string queryText) {
    QueryTokenizer tokenizer;
    QueryParser parser(dimension_, tokenizer.tokenize(queryText), queryText);
    QueryExecutor executor(parser.parse(), *this);

    return executor.execute();
}

void FunctionDB::registerBuiltInFunctions() {
    SimilarityFunction zeroMAE = BuiltInFunctions::createZeroMAE(dimension_);
    functions_.emplace("zeroMAE", RegisteredFunction{zeroMAE, 0, true});

    SimilarityFunction identityFunction = BuiltInFunctions::createIdentityMAE(dimension_);
    functions_.emplace("identityMAE", RegisteredFunction{identityFunction, 0, true});
}
