#pragma once

#include <cstdint>
#include <vector>

struct DataPoint {
    std::vector<double> values;
    std::uint64_t id;
};