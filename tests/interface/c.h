/* c.h - 2026-12-25 - G. R. Akhtar
   Functions in C90 that the cases declare, rightly and wrongly. */
#ifndef C_H
#define C_H

#include <assert.h>
#include <stddef.h>

struct Point { int x; };
enum Mood { GLAD, SAD };

int          next(int n);
int          code(int c);
int          sum(const int *v, int n);
int          sum_room(const int *v, size_t n);
int          weighted(const int *v, int times, int n);
double       corner(const double *const *m, int columns, int rows);
int          two_arrays(const int *a, const int *b, int n);
int          two_counts(const int *v, int n, int flags);
void         fill_rows(char *const *t, int n, int room);
void         show(const double *const *m, int rows, int columns);
int          text_hash(const char *s, int n);
void         upper(char *s, int n);
void         put_x(char *a, char *b);
void         put_second(char *s, int n, char *c);
void         add_all(int *a, double *b, int *c, double *d, int *e, double *f, int by, double x);

double       take_size(size_t n);
int          take_short(short n);
int          take_byte(unsigned char n);
double       take_float(float x);
int          take_point(struct Point p);
int          take_mood(enum Mood m);
void         take_any(void *p);
int          take_more(const char *text, ...);

unsigned     big(void);
int          minus(void);
int          status(void);
int          unsaid();
enum Mood    mood(void);
struct Point where(void);

int          write_text(char *s);
char        *copy_text(char *to, int room, const char *from);
void         swap_rows(double **m, int rows, int columns);
int          past(int *v, int n);
int          past_row(double *const *m, int rows, int columns);
int          risky(int n);

#endif
