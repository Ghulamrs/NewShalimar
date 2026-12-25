/* stats.c - 2026-12-25 - G. R. Akhtar */
#include "add3.h"
#include "mean.h"

double mean(const double *values, int count)
{
    double sum = 0.0;
    int i;
    for (i = 0; i < count; i++) sum += values[i];
    return sum / count;
}

int add3(int a, int b, int c)
{
    return a + b + c;
}
