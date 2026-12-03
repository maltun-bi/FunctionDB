#include <PredicateBuilder.h>
#include <algorithm>
#include <utility>

PredicateFunction allOf(std::vector<PredicateFunction> predicates) {
    return [predicates = std::move(predicates)](const DataPoint &point) {
        return std::all_of(
            predicates.begin(), predicates.end(),
            [&point](const PredicateFunction &predicate) { return predicate(point); });
    };
}
PredicateFunction anyOf(std::vector<PredicateFunction> predicates) {
    return [predicates = std::move(predicates)](const DataPoint &point) {
        return std::any_of(
            predicates.begin(), predicates.end(),
            [&point](const PredicateFunction &predicate) { return predicate(point); });
    };
}
PredicateFunction negate(PredicateFunction predicate) {
    return [predicate = std::move(predicate)](const DataPoint &point) { return !predicate(point); };
}