// shapes.h - 2026-12-25 - G. R. Akhtar
// Ordinary C++11, which knows nothing of Shalimar.
#pragma once

#include <algorithm>
#include <string>
#include <vector>

namespace geo {

double area(double side);
double area(double width, double height);
double square(double side);

double median(std::vector<double> values);
void   normalise(double *values, int count);
void   divide(int whole, int by, int &quotient, int &remainder);

int  longest(const std::vector<std::string> &names);
int  isPalindrome(const std::string &text);

template <class T> T largest(const T *values, int count) { return *std::max_element(values, values + count); }
int largestMark(const int *marks, int count);

}
