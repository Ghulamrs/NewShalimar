#include "multiply.h"
#include <stdexcept>

void multiply(const double *const *m, int rows, int columns, const double *x, int nx, double *y, int ny) {
    if (nx != columns || ny != rows) throw std::invalid_argument("the sizes do not agree");
    for (int i = 0; i < rows; ++i) {
        y[i] = 0.0;
        for (int j = 0; j < columns; ++j) y[i] += m[i][j] * x[j];
    }
}
