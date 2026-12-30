/*
 * Integers from text: strtol and its relatives, atoi (C17 7.22.1.2, 7.22.1.4). No digits
 * is not an error: the result is 0 and *end is the start of the text. An unknown base is
 * EINVAL.
 */

#include <errno.h>
#include <stddef.h>
#include <stdlib.h>

#include "number-text.h"

/* The digits without their sign. The magnitude is ULONG_MAX, and *range is set, if they do
 * not fit in 64 bits. */
static unsigned long magnitude(const char *text, char **end, int base, int *negative,
                               int *range)
{
    const char *s = text;
    unsigned long value = 0;

    *negative = 0;
    *range = 0;
    if (end != NULL)
        *end = (char *)text;
    if (base < 0 || base == 1 || base > 36) {
        errno = EINVAL;
        return 0;
    }
    while (slop_is_space(*s))
        s++;
    if (*s == '+' || *s == '-')
        *negative = *s++ == '-';
    /* "0x" is a prefix only if a digit follows; otherwise the number is its 0. */
    if ((base == 0 || base == 16) && s[0] == '0' && (s[1] == 'x' || s[1] == 'X') &&
        slop_digit_value(s[2]) < 16) {
        s += 2;
        base = 16;
    }
    if (base == 0)
        base = *s == '0' ? 8 : 10;
    if (slop_digit_value(*s) >= base)
        return 0;
    for (; slop_digit_value(*s) < base; s++) {
        if (__builtin_mul_overflow(value, (unsigned long)base, &value) ||
            __builtin_add_overflow(value, (unsigned long)slop_digit_value(*s), &value))
            *range = 1;
    }
    if (end != NULL)
        *end = (char *)s;
    if (*range)
        errno = ERANGE;
    return *range ? ~0UL : value;
}

long strtol(const char *text, char **end, int base)
{
    int negative;
    int range;
    unsigned long value = magnitude(text, end, base, &negative, &range);
    unsigned long limit = (unsigned long)__LONG_MAX__ + (negative ? 1 : 0);

    if (value > limit) {
        errno = ERANGE;
        value = limit;
    }
    if (!negative)
        return (long)value;
    /* -value, also for the smallest long, whose magnitude is not a long. */
    return value == 0 ? 0 : -(long)(value - 1) - 1;
}

/* A minus sign negates in the unsigned type (C17 7.22.1.4p5): "-1" gives ULONG_MAX. */
unsigned long strtoul(const char *text, char **end, int base)
{
    int negative;
    int range;
    unsigned long value = magnitude(text, end, base, &negative, &range);

    return negative && !range ? 0 - value : value;
}

/* long long has the size of long on x86_64. */
long long strtoll(const char *text, char **end, int base)
{
    return strtol(text, end, base);
}

unsigned long long strtoull(const char *text, char **end, int base)
{
    return strtoul(text, end, base);
}

/* The standard leaves a value that does not fit undefined. Here atoi keeps the low 32
 * bits and atol gives the nearest long. */
int atoi(const char *text)
{
    return (int)strtol(text, NULL, 10);
}

long atol(const char *text)
{
    return strtol(text, NULL, 10);
}

long long atoll(const char *text)
{
    return strtol(text, NULL, 10);
}
