#include "Query.h"
#include "FunctionDB.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

const DataPoint &SearchResult::point() const { return point_; }

double SearchResult::score() const { return score_; }

Query &Query::usingFunction(std::string functionName) {
    functionName_ = functionName;
    ++functionSelectionCount_;
    return *this;
}

Query &Query::usingFunction(SimilarityFunction function) {
    function_ = std::move(function);
    ++functionSelectionCount_;
    return *this;
}

Query &Query::upperThreshold(double value) {
    upperThreshold_ = value;
    return *this;
}

Query &Query::lowerThreshold(double value) {
    lowerThreshold_ = value;
    return *this;
}

Query &Query::topK(std::size_t count) {
    topK_ = count;
    return *this;
}

Query &Query::orderBy(OrderField field, Order order) {
    orderField_ = field;
    order_ = order;
    return *this;
}

Query &Query::withParameters(std::vector<double> parameters) {
    parameters_ = std::move(parameters);
    return *this;
}

Query &Query::where(PredicateFunction predicate) {
    predicate_ = std::move(predicate);
    return *this;
}

void Query::validateQuery() const {
    if (functionSelectionCount_ > 1) {
        throw std::invalid_argument("Multiple similarity functions selected");
    }

    if (functionName_.empty() && !function_) {
        throw std::invalid_argument("No similarity function selected");
    }

    if (function_ && !*function_) {
        throw std::invalid_argument("Similarity function is empty");
    }

    if (topK_ && *topK_ == 0) {
        throw std::invalid_argument("topK must be greater than zero");
    }

    if (!std::isfinite(lowerThreshold_)) {
        throw std::invalid_argument("Lower Threshold must be finite");
    }

    if (!std::isfinite(upperThreshold_)) {
        throw std::invalid_argument("Upper Threshold must be finite");
    }

    if (!function_) {

        const auto *registeredFunction = database_.findFunction(functionName_);

        if (registeredFunction == nullptr) {
            throw std::invalid_argument("Unknown similarity function");
        }

        if (parameters_.size() != registeredFunction->parameterCount) {
            throw std::invalid_argument("Invalid number of parameters (Expected: " +
                                        std::to_string(registeredFunction->parameterCount) + ")");
        }
    }

    if (function_ && !parameters_.empty()) {
        throw std::invalid_argument("Direct similarity functions do not accept parameters");
    }
}

std::vector<SearchResult> Query::execute() {

    validateQuery();

    std::vector<SearchResult> results;

    SimilarityFunction function;
    if (function_) {
        function = *function_;
    } else {
        const auto *registeredFunction = database_.findFunction(functionName_);
        function = registeredFunction->function;
    }

    for (const DataPoint &point : database_.getPointsAll()) {

        double score = function(point, parameters_);

        if (score < lowerThreshold_ || score > upperThreshold_) {
            continue;
        }

        if (predicate_ && !(*predicate_)(point)) {
            continue;
        }

        results.push_back(SearchResult(point, score));
    }

    if (topK_ || orderField_) {
        const OrderField field = orderField_.value_or(OrderField::Score);
        auto orderingMethod = [this, field](const SearchResult &a, const SearchResult &b) {
            switch (order_) {
            case Order::Descending:
                return field == OrderField::Id ? a.point_.id > b.point_.id
                                               : a.score_ > b.score_;
            case Order::Ascending:
                return field == OrderField::Id ? a.point_.id < b.point_.id
                                               : a.score_ < b.score_;
            }
            return false;
        };

        std::sort(results.begin(), results.end(), orderingMethod);

        if (topK_ && results.size() > *topK_) {
            results.erase(results.begin() + *topK_, results.end());
        }
    }

    return results;
}
