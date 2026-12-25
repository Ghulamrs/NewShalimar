// p.cpp - 2026-12-25 - G. R. Akhtar
#include "p.h"
extern "C" {
#include "c.h"
}

#include <stdexcept>

namespace n {

int which(int) { return 1; }
int which(double) { return 2; }
int which(char) { return 3; }
int which_by(int &a) { a = 7; return 1; }
int which_by(double &a) { a = 7.5; return 2; }
int which_by(char &a) { a = 'z'; return 3; }
void put_y(char &a, char &) { a = 'X'; }
const double &bigger(const double &a, const double &b) { return a < b ? b : a; }
int &counter() {
    static int count = 0;
    ++count;
    return count;
}
int with_default(int a, int b) { return a + b; }

double total(const std::vector<std::vector<double>> &m) {
    double sum = 0;
    for (const auto &row : m)
        for (double x : row) sum += x;
    return sum;
}

static void refuse() { throw std::runtime_error("no"); }
int quiet(int a) noexcept {
    if (a) refuse();
    return 0;
}

}

extern "C" int risky(int n) {
    if (n > 1) throw std::runtime_error("behind a C header");
    return n;
}
