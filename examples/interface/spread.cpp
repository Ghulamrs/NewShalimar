#include "spread.h"
#include <algorithm>

void stats::spread(const double *values, int count, double &low, double &high) {
    const auto ends = std::minmax_element(values, values + count);
    low = *ends.first;
    high = *ends.second;
}
