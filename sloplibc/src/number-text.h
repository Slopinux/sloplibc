#ifndef SLOP_NUMBER_TEXT_H
#define SLOP_NUMBER_TEXT_H

/* Reading numbers from text: shared by strtol.c, strtod.c and scanf.c. */

/* isspace of the "C" locale, without linking ctype.o. */
static inline int slop_is_space(int c)
{
    return c == ' ' || (c >= '\t' && c <= '\r');
}

/* The value of c as a digit in base 36; 36 if it is none. */
static inline int slop_digit_value(int c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'z')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'Z')
        return c - 'A' + 10;
    return 36;
}

/* A tie between two doubles has at most 767 significant digits. The digits after the 770th
 * therefore only say "a little more", which one more digit expresses. */
#define SLOP_FLOAT_DIGITS 770

/*
 * A floating-point number that is read one character at a time (C17 7.22.1.3). Start with
 * all zero. The value is 0.digit[0]digit[1]... times the base to the power of point, times
 * 10 (or 2 for hexadecimal digits) to the power of the exponent.
 */
struct slop_float_text {
    unsigned char state;     /* enum in strtod.c */
    unsigned char negative;
    unsigned char hex;
    unsigned char matched;   /* characters of "infinity" or "nan" */
    unsigned char more;      /* a digit that is not 0 was left out */
    unsigned char exp_negative;
    unsigned char digit[SLOP_FLOAT_DIGITS];
    int digits;
    long point;
    long exponent;
};

/* Takes c if the text so far with c is the beginning of a number: 1, otherwise 0. */
int slop_float_take(struct slop_float_text *t, int c);

/* Is what was taken a whole number, and not only the beginning of one? */
int slop_float_whole(const struct slop_float_text *t);

/*
 * The nearest double, or the nearest float as a double, ties to even. An unfinished end
 * ("1e+", "0x", "infin") does not count. Sets errno to ERANGE if the number is too large
 * (the result is an infinity), or if it is inexact and smaller than any normal number.
 */
double slop_float_value(const struct slop_float_text *t, int single);

#endif
