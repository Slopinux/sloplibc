/* Functions for the greatest-width integers (C17 7.8.2), which are long on x86_64. */

#include <inttypes.h>
#include <stdlib.h>

intmax_t strtoimax(const char *text, char **end, int base)
{
    return strtol(text, end, base);
}

uintmax_t strtoumax(const char *text, char **end, int base)
{
    return strtoul(text, end, base);
}

intmax_t imaxabs(intmax_t j)
{
    return j < 0 ? -j : j;
}

imaxdiv_t imaxdiv(intmax_t numer, intmax_t denom)
{
    return (imaxdiv_t){numer / denom, numer % denom};
}
