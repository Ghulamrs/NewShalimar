// p.h - 2026-12-25 - G. R. Akhtar
// Functions in C++11 that the cases declare, rightly and wrongly.
#pragma once

#include <initializer_list>
#include <string>
#include <vector>

namespace n {

enum Status { Go, Stop };
enum Unsigned : unsigned { U1 };
enum Long : long long { L1 };

int    which(int a);
int    which(double a);
int    which(char a);
int    which_by(int &a);
int    which_by(double &a);
int    which_by(char &a);
void   put_y(char &a, char &b);
const double &bigger(const double &a, const double &b);
int   &counter();
int    with_default(int a, int b = 40);
double total(const std::vector<std::vector<double>> &m);
int    quiet(int a) noexcept;
template <class T> void exchange(T &a, T &b) { const T kept = a; a = b; b = kept; }

template <class T> int    any(const T &) { return sizeof(T); }
template <class... T> int pack(int, T...) { return 0; }
int  narrow(unsigned a);
int  narrow(std::string a);
int  two(short a);
int  two(unsigned a);
int  flag(bool b);
int  wide(wchar_t c);
void by_pointer(int *p);
void by_value(int p);
void by_const(const int &p);
int  by_long(long &v);
int  by_move(int &&p);
int  by_function(int (*f)(int));
int  text_pointer(const char *&s);
int  pointer_pointer(int *const &p);
int  braces(std::initializer_list<int> l);
void grow(std::vector<double> &v);
void put_status(Status s);
void status_by(Status &s);

bool             yes();
Unsigned         an_unsigned();
Long             a_long();
std::vector<int> all();

}
