#include "SimilarityBuilder.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>

SimilarityBuilder &SimilarityBuilder::withErrorMetric(ErrorMetric metric) {
    errorMetric_ = metric;
    return *this;
}

SimilarityBuilder &SimilarityBuilder::withAggregation(Aggregation aggregation) {
    aggregation_ = aggregation;
    return *this;
}

SimilarityBuilder &SimilarityBuilder::withScoreMapping(ScoreMapping mapping) {
    scoreMapping_ = mapping;
    return *this;
}
SimilarityBuilder &SimilarityBuilder::withResidual(SimilarityFunction residualFunction) {
    if (!residualFunction) {
        throw std::invalid_argument("Similarity function is empty");
    }
    residuals_.push_back(residualFunction);
    return *this;
}

ErrorFunction SimilarityBuilder::createErrorFunction() const {
    ErrorFunction errorFunction;
    switch (errorMetric_) {
    case ErrorMetric::None:
        errorFunction = [](double value) { return value; };
        break;
    case ErrorMetric::Squared:
        errorFunction = [](double value) { return (value * value); };
        break;
    case ErrorMetric::Absolute:
        errorFunction = [](double value) { return std::abs(value); };
        break;
    };

    return errorFunction;
}

AggregationFunction SimilarityBuilder::createAggregationFunction() const {
    AggregationFunction aggregationFunction;
    switch (aggregation_) {
    case Aggregation::Maximum:
        aggregationFunction = [](const std::vector<double> &values) {
            return *std::max_element(values.begin(), values.end());
        };
        break;
    case Aggregation::Minimum:
        aggregationFunction = [](const std::vector<double> &values) {
            return *std::min_element(values.begin(), values.end());
        };
        break;
    case Aggregation::Mean:
        aggregationFunction = [](const std::vector<double> &values) {
            return std::accumulate(values.begin(), values.end(), 0.0) / values.size();
        };
        break;
    case Aggregation::Sum:
        aggregationFunction = [](const std::vector<double> &values) {
            return std::accumulate(values.begin(), values.end(), 0.0);
        };
        break;
    }
    return aggregationFunction;
}

ScoreFunction SimilarityBuilder::createScoreFunction() const {
    ScoreFunction scoreFunction;
    switch (scoreMapping_) {
    case ScoreMapping::None:
        scoreFunction = [](double error) { return error; };
        break;
    case ScoreMapping::InverseOnePlus:
        scoreFunction = [](double error) { return 1 / (1 + error); };
        break;
    }
    return scoreFunction;
}

void SimilarityBuilder::validateBuild() const {
    if (residuals_.empty()) {
        throw std::invalid_argument("No residual function has been set");
    }
}

SimilarityFunction SimilarityBuilder::build() const {

    validateBuild();

    ErrorFunction errorFunction = createErrorFunction();
    AggregationFunction aggregationFunction = createAggregationFunction();
    ScoreFunction scoreFunction = createScoreFunction();

    return [errorFunction, aggregationFunction, scoreFunction,
            residuals = residuals_](const DataPoint &point, const std::vector<double> &parameters) {
        std::vector<double> error;

        for (const auto &residual : residuals) {
            error.push_back(errorFunction(residual(point, parameters)));
        }

        return scoreFunction(aggregationFunction(error));
    };
}
