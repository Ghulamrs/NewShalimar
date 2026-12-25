/* stats.c - 2026-12-25 - G. R. Akhtar */
#include "stats.h"

#include <stdio.h>
#include <string.h>

double mean(const double *values, int count)
{
    double sum = 0.0;
    int i;
    for (i = 0; i < count; i++) sum += values[i];
    return sum / count;
}

void range(const double *values, int count, double *low, double *high)
{
    int i;
    *low = *high = values[0];
    for (i = 1; i < count; i++) {
        if (values[i] < *low) *low = values[i];
        if (values[i] > *high) *high = values[i];
    }
}

void scale(double *values, int count, double by)
{
    int i;
    for (i = 0; i < count; i++) values[i] *= by;
}

void transpose(double *const *from, int rows, int columns, double *const *to, int to_rows, int to_columns)
{
    int i, j;
    for (i = 0; i < rows && i < to_columns; i++)
        for (j = 0; j < columns && j < to_rows; j++) to[j][i] = from[i][j];
}

int count_letter(const char *text, char letter)
{
    int found = 0;
    while (*text) found += *text++ == letter;
    return found;
}

int label(char *out, int room, const char *name, int number)
{
    char made[64];
    sprintf(made, "%.40s-%03d", name, number);
    strncpy(out, made, (size_t)room - 1);
    out[room - 1] = '\0';
    return (int)strlen(out);
}

char next_letter(char *letter)
{
    return ++*letter;
}
