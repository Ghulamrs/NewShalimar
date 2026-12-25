// shapes.cpp - 2026-12-25 - G. R. Akhtar
#include "shapes.h"
#include "plain.h"

#include <cctype>
#include <memory>
#include <numeric>
#include <stdexcept>

namespace geo {

namespace {

class Shape {
public:
    virtual ~Shape() {}
    virtual double area() const = 0;
};

class Rectangle : public Shape {
public:
    Rectangle(double width, double height) : width_(width), height_(height) {
        if (width < 0 || height < 0) throw std::invalid_argument("a side is negative");
    }
    double area() const override { return width_ * height_; }

private:
    double width_, height_;
};

}

double area(double side) { return area(side, side); }

double area(double width, double height) {
    std::unique_ptr<Shape> shape(new Rectangle(width, height));
    return shape->area();
}

double square(double side) { return area(side); }

int largestMark(const int *marks, int count) { return largest(marks, count); }

double median(std::vector<double> values) {
    std::sort(values.begin(), values.end());
    const auto middle = values.size() / 2;
    return values.size() % 2 ? values[middle] : (values[middle - 1] + values[middle]) / 2;
}

void normalise(double *values, int count) {
    const double sum = std::accumulate(values, values + count, 0.0);
    std::for_each(values, values + count, [sum](double &value) { value /= sum; });
}

void divide(int whole, int by, int &quotient, int &remainder) {
    if (by == 0) throw std::domain_error("division by zero");
    quotient = whole / by;
    remainder = whole % by;
}

int longest(const std::vector<std::string> &names) {
    int best = 0;
    for (std::vector<std::string>::size_type i = 0; i < names.size(); ++i)
        if (names[i].size() > names[best].size()) best = static_cast<int>(i);
    return best;
}

int isPalindrome(const std::string &text) {
    std::string letters;
    for (char c : text)
        if (std::isalpha(static_cast<unsigned char>(c))) letters += static_cast<char>(std::tolower(c));
    return std::equal(letters.begin(), letters.end(), letters.rbegin());
}

}

int plain(int a) { return a + 1; }
