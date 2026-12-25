#include "names.h"
int hash(int a) { return a + 1; }
int move(int a) { return a + 2; }
double blend(const std::vector<double> &a, const std::vector<double> &b, double k) {
    double sum = 0;
    for (std::vector<double>::size_type i = 0; i < a.size(); ++i) sum += a[i] + k * b[i];
    return sum;
}
