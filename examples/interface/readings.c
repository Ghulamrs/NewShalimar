#include "mean.h"
#include "shift.h"

double mean(const double *values, int count)
{
    double sum = 0.0;
    int i;
    for (i = 0; i < count; i++) sum += values[i];
    return sum / count;
}

void shift(double *values, int count, double by)
{
    int i;
    for (i = 0; i < count; i++) values[i] += by;
}
