/* stats.h - 2026-12-25 - G. R. Akhtar
   Ordinary C90, which knows nothing of Shalimar. */
#ifndef STATS_H
#define STATS_H

double mean(const double *values, int count);
void   range(const double *values, int count, double *low, double *high);
void   scale(double *values, int count, double by);
void   transpose(double *const *from, int rows, int columns, double *const *to, int to_rows, int to_columns);
int    count_letter(const char *text, char letter);
int    label(char *out, int room, const char *name, int number);
char   next_letter(char *letter);

#endif
