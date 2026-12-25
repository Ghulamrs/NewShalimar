#include "balance.h"

double balance(double amount, double rate, int years)
{
    while (years-- > 0) amount += amount * rate / 100.0;
    return amount;
}
