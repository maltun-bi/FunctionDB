#pragma once

#include "DataPoint.h"
#include "FunctionTypes.h"

#include <functional>
#include <vector>

enum class ErrorMetric { Absolute, Squared, None };

enum class Aggregation { Sum, Mean, Maximum, Minimum };

enum class ScoreMapping { InverseOnePlus, None };

using ResidualFunction = std::function<double(const DataPoint &)>;

using ErrorFunction = std::function<double(double)>;

using AggregationFunction = std::function<double(const std::vector<double> &)>;

using ScoreFunction = std::function<double(double)>;

class SimilarityBuilder {
  public:
    SimilarityBuilder &withErrorMetric(ErrorMetric metric);
    SimilarityBuilder &withAggregation(Aggregation aggregation);
    SimilarityBuilder &withScoreMapping(ScoreMapping mapping);
    SimilarityBuilder &withResidual(SimilarityFunction residualFunction);

    SimilarityFunction build() const;

  private:
    ErrorFunction createErrorFunction() const;
    AggregationFunction createAggregationFunction() const;
    ScoreFunction createScoreFunction() const;

    void validateBuild() const;

    ErrorMetric errorMetric_ = ErrorMetric::None;
    Aggregation aggregation_ = Aggregation::Sum;
    ScoreMapping scoreMapping_ = ScoreMapping::None;
    std::vector<SimilarityFunction> residuals_;
};