/*
 * Floating-point numbers from text: strtod, strtof, atof (C17 7.22.1.3), and the reader
 * that scanf uses too. The "C" locale: the point is '.'.
 *
 * The result is exact, then rounded once, half to even. The digits are an integer D, so the
 * number is D x 10^E = D x 5^E x 2^E. 5^E or 5^-E is computed exactly with a big integer,
 * and a binary long division gives the first 64 bits of the quotient and whether anything
 * is left. No floating-point arithmetic is used.
 */

#include <errno.h>
#include <stddef.h>
#include <stdlib.h>

#include "number-text.h"

enum {
    START,      /* nothing */
    SIGNED,     /* a sign */
    ZERO,       /* "0", which an x can follow */
    INTEGER,    /* digits */
    POINT,      /* a point without a digit before it, or "0x" (hex) */
    FRACTION,   /* a point with a digit before or after it */
    EXPONENT,   /* e or p */
    EXP_SIGNED, /* and a sign */
    EXP_DIGITS, /* and digits */
    INF,        /* "i" to "infinity" */
    NOT_A_NUMBER, /* "n" to "nan" */
    NAN_TEXT,   /* "nan(" and what follows */
    NAN_END     /* "nan(...)" */
};

static int lower(int c)
{
    return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c;
}

static void add_digit(struct slop_float_text *t, int value, int fraction)
{
    if (t->digits == 0 && value == 0) {
        /* Leading zeros only move the point. */
        t->point -= fraction;
        return;
    }
    if (t->digits < SLOP_FLOAT_DIGITS)
        t->digit[t->digits++] = (unsigned char)value;
    else if (value != 0)
        t->more = 1;
    t->point += !fraction;
}

static int take_word(struct slop_float_text *t, const char *word, int c)
{
    if (word[t->matched] == '\0' || lower(c) != word[t->matched])
        return 0;
    t->matched++;
    return 1;
}

int slop_float_take(struct slop_float_text *t, int c)
{
    int value = slop_digit_value(c);
    int is_digit = value < (t->hex ? 16 : 10);

    switch (t->state) {
    case START:
        if (c == '+' || c == '-') {
            t->negative = c == '-';
            t->state = SIGNED;
            return 1;
        }
        /* fall through */
    case SIGNED:
        if (lower(c) == 'i' || lower(c) == 'n') {
            t->state = lower(c) == 'i' ? INF : NOT_A_NUMBER;
            t->matched = 1;
            return 1;
        }
        if (c == '0') {
            t->state = ZERO;
            return 1;
        }
        if (c == '.') {
            t->state = POINT;
            return 1;
        }
        if (!is_digit)
            return 0;
        t->state = INTEGER;
        add_digit(t, value, 0);
        return 1;
    case ZERO:
        if (lower(c) == 'x') {
            t->hex = 1;
            t->state = POINT;
            t->matched = 1; /* the point itself can still come */
            return 1;
        }
        t->state = INTEGER;
        /* fall through */
    case INTEGER:
    case FRACTION:
        if (is_digit) {
            add_digit(t, value, t->state == FRACTION);
            return 1;
        }
        if (c == '.' && t->state == INTEGER) {
            t->state = FRACTION;
            return 1;
        }
        if (lower(c) == (t->hex ? 'p' : 'e')) {
            t->state = EXPONENT;
            return 1;
        }
        return 0;
    case POINT:
        if (c == '.' && t->matched) {
            t->matched = 0;
            return 1;
        }
        if (!is_digit)
            return 0;
        t->state = t->matched ? INTEGER : FRACTION;
        add_digit(t, value, t->state == FRACTION);
        return 1;
    case EXPONENT:
        if (c == '+' || c == '-') {
            t->exp_negative = c == '-';
            t->state = EXP_SIGNED;
            return 1;
        }
        /* fall through */
    case EXP_SIGNED:
    case EXP_DIGITS:
        if (c < '0' || c > '9')
            return 0;
        t->state = EXP_DIGITS;
        /* No text is long enough for its point to make up for a larger exponent. */
        if (t->exponent < 100000000000000000L)
            t->exponent = t->exponent * 10 + (c - '0');
        return 1;
    case INF:
        return take_word(t, "infinity", c);
    case NOT_A_NUMBER:
        if (t->matched == 3 && c == '(') {
            t->state = NAN_TEXT;
            return 1;
        }
        return take_word(t, "nan", c);
    case NAN_TEXT:
        if (c == ')') {
            t->state = NAN_END;
            return 1;
        }
        return value < 36 || c == '_';
    default:
        return 0;
    }
}

int slop_float_whole(const struct slop_float_text *t)
{
    switch (t->state) {
    case ZERO:
    case INTEGER:
    case FRACTION:
    case EXP_DIGITS:
    case NAN_END:
        return 1;
    case INF:
        return t->matched == 3 || t->matched == 8;
    case NOT_A_NUMBER:
        return t->matched == 3;
    default:
        return 0;
    }
}

/* The largest numbers are 771 digits and 5^1101: less than 2^2563. */
#define LIMBS 82

struct big {
    unsigned int limb[LIMBS]; /* the lowest first */
    int n;                    /* limbs in use; the highest is not 0 */
};

/* b = b * factor + add. The bound above means that a carry always has room; the check
 * keeps the access in the array for any input. */
static void multiply(struct big *b, unsigned int factor, unsigned int add)
{
    unsigned long carry = add;

    for (int i = 0; i < b->n; i++) {
        carry += (unsigned long)b->limb[i] * factor;
        b->limb[i] = (unsigned int)carry;
        carry >>= 32;
    }
    if (carry != 0 && b->n < LIMBS)
        b->limb[b->n++] = (unsigned int)carry;
}

static void multiply_by_5(struct big *b, long times)
{
    for (; times >= 13; times -= 13)
        multiply(b, 1220703125, 0); /* 5^13 */
    for (; times > 0; times--)
        multiply(b, 5, 0);
}

static int bit_length(const struct big *b)
{
    int bits = b->n * 32;

    for (unsigned int top = b->limb[b->n - 1]; !(top & 0x80000000U); top <<= 1)
        bits--;
    return bits;
}

static void shift_left(struct big *b, int bits)
{
    int limbs = bits / 32;

    if (limbs != 0) {
        for (int i = b->n - 1; i >= 0; i--) {
            if (i + limbs < LIMBS)
                b->limb[i + limbs] = b->limb[i];
        }
        for (int i = 0; i < limbs; i++)
            b->limb[i] = 0;
        b->n += limbs;
    }
    multiply(b, 1U << (bits % 32), 0);
}

static int is_less(const struct big *a, const struct big *b)
{
    if (a->n != b->n)
        return a->n < b->n;
    for (int i = a->n - 1; i >= 0; i--) {
        if (a->limb[i] != b->limb[i])
            return a->limb[i] < b->limb[i];
    }
    return 0;
}

/* a -= b, for a >= b. */
static void subtract(struct big *a, const struct big *b)
{
    unsigned long borrow = 0;

    for (int i = 0; i < a->n; i++) {
        unsigned long x = (unsigned long)a->limb[i] - (i < b->n ? b->limb[i] : 0) - borrow;

        a->limb[i] = (unsigned int)x;
        borrow = x >> 63;
    }
    while (a->n > 0 && a->limb[a->n - 1] == 0)
        a->n--;
}

/* A positive number: top x 2^exponent, with the highest bit of top set, and a little more
 * (less than one unit of top) if more is set. */
struct binary {
    unsigned long top;
    long exponent;
    int more;
};

static struct binary from_hex(const struct slop_float_text *t, long exponent)
{
    struct binary r = {0, 4 * (t->point - 16) + exponent, t->more};

    for (int i = 0; i < 16; i++)
        r.top = r.top << 4 | (i < t->digits ? t->digit[i] : 0);
    for (int i = 16; i < t->digits; i++)
        r.more |= t->digit[i] != 0;
    while (!(r.top >> 63)) {
        r.top <<= 1;
        r.exponent--;
    }
    return r;
}

static struct binary from_decimal(const struct slop_float_text *t, long exponent)
{
    struct big number = {.n = 0};
    struct big divisor = {.limb = {1}, .n = 1};
    struct binary r = {0, 0, 0};
    long point = t->point + exponent;
    int shift;

    /* 10^(point - 1) <= number < 10^point. Far outside the range of double, any number
     * that is also outside will do. */
    if (point > 310 || point < -330)
        return (struct binary){1UL << 63, point > 0 ? 5000 : -5000, 1};

    for (int i = 0; i < t->digits; i++)
        multiply(&number, 10, t->digit[i]);
    point -= t->digits;
    if (t->more) {
        multiply(&number, 10, 1);
        point--;
    }
    multiply_by_5(point >= 0 ? &number : &divisor, point >= 0 ? point : -point);

    /* Align both, so that 1 <= number / divisor < 2. */
    shift = bit_length(&number) - bit_length(&divisor);
    if (shift > 0)
        shift_left(&divisor, shift);
    else
        shift_left(&number, -shift);
    if (is_less(&number, &divisor)) {
        shift_left(&number, 1);
        shift--;
    }
    for (int i = 0; i < 64; i++) {
        r.top <<= 1;
        if (!is_less(&number, &divisor)) {
            subtract(&number, &divisor);
            r.top |= 1;
        }
        if (number.n != 0)
            shift_left(&number, 1);
    }
    r.exponent = point + shift - 63;
    r.more = number.n != 0;
    return r;
}

union double_bits {
    unsigned long u;
    double d;
};

static double make(int negative, unsigned long bits)
{
    union double_bits v = {.u = bits | (unsigned long)negative << 63};

    return v.d;
}

#define INFINITE 0x7ff0000000000000UL
#define QUIET_NAN 0x7ff8000000000000UL

static double round_to_type(struct binary r, int negative, int single)
{
    const int bits = single ? 24 : 53;
    const long lowest = single ? -149 : -1074;    /* the exponent of the smallest number */
    const long highest = single ? 127 : 1023;     /* of the highest bit of the largest */
    const long top = r.exponent + 63;             /* of the highest bit of this one */
    long last = top - bits + 1;                   /* of the last bit that is kept */
    unsigned long kept = 0;
    unsigned long rest = r.top;
    unsigned long half = 1UL << 63;
    int normal = top >= lowest + bits - 1;

    /* Just below the smallest normal number, and rounded up to it: not an underflow. */
    if (top == lowest + bits - 2 && r.top >= ((2UL << bits) - 1) << (63 - bits))
        normal = 1;
    if (last < lowest)
        last = lowest;
    if (last - r.exponent < 64) {
        kept = r.top >> (last - r.exponent);
        half = 1UL << (last - r.exponent - 1);
        rest = r.top & (2 * half - 1);
    } else if (last - r.exponent > 64) {
        rest = 0;
        r.more = 1;
    }
    if (!normal && (rest != 0 || r.more))
        errno = ERANGE;
    if (rest > half || (rest == half && (r.more || (kept & 1))))
        kept++;
    if (kept >> bits) {
        kept >>= 1;
        last++;
    }
    if (last + bits - 1 > highest) {
        errno = ERANGE;
        return make(negative, INFINITE);
    }
    if (kept == 0)
        return make(negative, 0);
    while (!(kept >> 52) && last > -1074) {
        kept <<= 1;
        last--;
    }
    /* A subnormal double has exponent field 0 and no hidden bit. */
    if (!(kept >> 52))
        return make(negative, kept);
    return make(negative, (unsigned long)(last + 1075) << 52 | (kept & ~(1UL << 52)));
}

double slop_float_value(const struct slop_float_text *t, int single)
{
    long exponent = t->exp_negative ? -t->exponent : t->exponent;

    if (t->state == INF)
        return make(t->negative, INFINITE);
    if (t->state == NOT_A_NUMBER || t->state == NAN_TEXT || t->state == NAN_END)
        return make(t->negative, QUIET_NAN);
    if (t->digits == 0)
        return make(t->negative, 0);
    return round_to_type(t->hex ? from_hex(t, exponent) : from_decimal(t, exponent),
                         t->negative, single);
}

static double convert(const char *text, char **end, int single)
{
    struct slop_float_text t = {0};
    const char *s = text;
    const char *whole = text;

    while (slop_is_space(*s))
        s++;
    while (slop_float_take(&t, (unsigned char)*s)) {
        s++;
        if (slop_float_whole(&t))
            whole = s;
    }
    if (end != NULL)
        *end = (char *)whole;
    return whole == text ? 0 : slop_float_value(&t, single);
}

double strtod(const char *text, char **end)
{
    return convert(text, end, 0);
}

float strtof(const char *text, char **end)
{
    return (float)convert(text, end, 1);
}

double atof(const char *text)
{
    return convert(text, NULL, 0);
}
