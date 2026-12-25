/* c.c - 2026-12-25 - G. R. Akhtar */
#include "c.h"
#include "only_c.h"

int next(int n) { return n + 1; }
int code(int c) { return c; }
int sum(const int *v, int n) { int s = 0; while (n-- > 0) s += v[n]; return s; }
int sum_room(const int *v, size_t n) { return sum(v, (int)n); }

void fill_rows(char *const *t, int n, int room)
{
    int i, j;
    for (i = 0; i < n; i++) {
        for (j = 0; j + 1 < room; j++) t[i][j] = (char)('a' + i);
        t[i][room - 1] = '\0';
    }
}

int text_hash(const char *s, int n)
{
    int h = 0, i;
    for (i = 0; i < n && s[i]; i++) h = h * 7 + s[i];
    return h;
}

void upper(char *s, int n)
{
    int i;
    for (i = 0; i < n && s[i]; i++)
        if (s[i] >= 'a' && s[i] <= 'z') s[i] -= 32;
}

void put_x(char *a, char *b) { *a = 'X'; (void)b; }
void put_second(char *s, int n, char *c) { if (n > 1) s[1] = 'X'; (void)c; }

void add_all(int *a, double *b, int *c, double *d, int *e, double *f, int by, double x)
{
    *a += by; *c += by; *e += by;
    *b += x; *d += x; *f += x;
}

int status(void) { return 5; }
int unsaid(a, b) int a; int b; { return a + b; }

int past(int *v, int n) { v[n] = 1; return n; }
int past_row(double *const *m, int rows, int columns) { m[rows - 1][columns] = 1.5; return 0; }

int weighted(const int *v, int times, int n)
{
    return times * sum(v, n);
}

int only_c(int a)
{
    return a;
}

double corner(const double *const *m, int columns, int rows)
{
    return m[rows - 1][columns - 1];
}
