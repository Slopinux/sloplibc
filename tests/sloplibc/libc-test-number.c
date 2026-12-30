/*
 * Numbers from text (sloplibc-003): strtol and its relatives, atoi, strtod, strtof, atof,
 * and <inttypes.h>. strtod-cases.h has generated numbers with their exact results.
 */

#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libc-test.h"

struct strtod_case {
    const char *text;
    unsigned long bits;
    unsigned int single_bits;
    int range;
    int single_range;
};
#include "strtod-cases.h"

static void test_signed(void)
{
    static const struct {
        const char *text;
        int base;
        long value;
        int used;
        int error;
    } cases[] = {
        {"0", 10, 0, 1, 0},
        {"42", 10, 42, 2, 0},
        {" \t\n\v\f\r+17x", 10, 17, 9, 0},
        {"-8", 0, -8, 2, 0},
        {"", 10, 0, 0, 0},
        {"   ", 10, 0, 0, 0},
        {"+", 10, 0, 0, 0},
        {" - 1", 10, 0, 0, 0},
        {"+-1", 10, 0, 0, 0},
        {"abc", 10, 0, 0, 0},
        {"\xb2", 10, 0, 0, 0},
        {"9223372036854775807", 10, LONG_MAX, 19, 0},
        {"9223372036854775808", 10, LONG_MAX, 19, ERANGE},
        {"-9223372036854775808", 10, LONG_MIN, 20, 0},
        {"-9223372036854775809", 10, LONG_MIN, 20, ERANGE},
        {"18446744073709551616", 10, LONG_MAX, 20, ERANGE},
        {"-99999999999999999999999z", 10, LONG_MIN, 24, ERANGE},
        {"0x1F", 0, 31, 4, 0},
        {"0X1f", 16, 31, 4, 0},
        {"-0x10", 0, -16, 5, 0},
        {"0x", 0, 0, 1, 0},
        {"0xg", 16, 0, 1, 0},
        {"0x10", 10, 0, 1, 0},
        {"0x10", 36, 33 * 36 * 36 + 36, 4, 0},
        {"017", 0, 15, 3, 0},
        {"08", 0, 0, 1, 0},
        {"017", 10, 17, 3, 0},
        {"102", 2, 2, 2, 0},
        {"zZ", 36, 35 * 36 + 35, 2, 0},
        {"1", 1, 0, 0, EINVAL},
        {"1", -1, 0, 0, EINVAL},
        {"1", 37, 0, 0, EINVAL},
    };

    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        char *end = NULL;
        char what[96];

        (void)snprintf(what, sizeof what, "strtol(\"%s\", base %d)", cases[i].text,
                       cases[i].base);
        errno = 0;
        expect(strtol(cases[i].text, &end, cases[i].base) == cases[i].value &&
               end == cases[i].text + cases[i].used && errno == cases[i].error, what);
        errno = 0;
        expect(strtoll(cases[i].text, NULL, cases[i].base) == cases[i].value &&
               errno == cases[i].error, what);
        end = NULL;
        expect(strtoimax(cases[i].text, &end, cases[i].base) == cases[i].value &&
               end == cases[i].text + cases[i].used, what);
    }
    errno = EBADF;
    expect(strtol("5", NULL, 10) == 5 && errno == EBADF, "strtol keeps errno on success");
}

static void test_unsigned(void)
{
    char *end = NULL;

    errno = 0;
    expect(strtoul("18446744073709551615", NULL, 10) == ULONG_MAX && errno == 0,
           "strtoul takes ULONG_MAX");
    expect(strtoul("-1", NULL, 10) == ULONG_MAX && errno == 0, "strtoul negates in its type");
    expect(strtoul("-18446744073709551615", NULL, 10) == 1 && errno == 0,
           "strtoul negates ULONG_MAX");
    expect(strtoul("18446744073709551616!", &end, 10) == ULONG_MAX && errno == ERANGE &&
           *end == '!', "strtoul reports a number that is too large, behind all its digits");
    errno = 0;
    expect(strtoul("-18446744073709551616", NULL, 10) == ULONG_MAX && errno == ERANGE,
           "strtoul reports a negated number that is too large");
    errno = 0;
    expect(strtoull("ffffffffffffffff", NULL, 16) == ULLONG_MAX && errno == 0 &&
           strtoumax("0777", NULL, 0) == 0777, "strtoull and strtoumax");
    expect(atoi("  -12monkeys") == -12 && atoi("x") == 0 && atoi("2147483647") == INT_MAX &&
           atoi("-2147483648") == INT_MIN && atol("-5000000000") == -5000000000L &&
           atoll("5000000000") == 5000000000LL, "atoi, atol and atoll");
}

static void test_inttypes(void)
{
    char text[128];
    imaxdiv_t r = imaxdiv(-7, 2);

    expect(r.quot == -3 && r.rem == -1 && imaxabs(INTMAX_MIN + 1) == INTMAX_MAX,
           "imaxdiv and imaxabs");
    expect(snprintf(text, sizeof text, "%" PRId8 " %" PRIu16 " %" PRIx32 " %" PRId64 " %"
                    PRIXMAX " %" PRIoPTR " %" PRIdFAST16 " %" PRIuLEAST64, (int8_t)-1,
                    (uint16_t)65535, UINT32_MAX, INT64_MIN, UINTMAX_MAX, (intptr_t)8,
                    (int_fast16_t)INT_FAST16_MAX, (uint_least64_t)3) > 0 &&
           strcmp(text, "-1 65535 ffffffff -9223372036854775808 FFFFFFFFFFFFFFFF 10 "
                        "9223372036854775807 3") == 0, "the printf formats of inttypes.h");
}

static unsigned long bits_of(double value)
{
    unsigned long bits;

    memcpy(&bits, &value, sizeof bits);
    return bits;
}

static unsigned int single_bits_of(float value)
{
    unsigned int bits;

    memcpy(&bits, &value, sizeof bits);
    return bits;
}

static void test_float_values(void)
{
    for (size_t i = 0; i < sizeof strtod_cases / sizeof strtod_cases[0]; i++) {
        const struct strtod_case *c = &strtod_cases[i];
        char *end = NULL;
        char what[96];

        (void)snprintf(what, sizeof what, "strtod(\"%.60s\")", c->text);
        errno = 0;
        expect(bits_of(strtod(c->text, &end)) == c->bits && end == c->text + strlen(c->text) &&
               errno == (c->range ? ERANGE : 0), what);
        what[5] = 'f';
        errno = 0;
        expect(single_bits_of(strtof(c->text, &end)) == c->single_bits &&
               end == c->text + strlen(c->text) && errno == (c->single_range ? ERANGE : 0),
               what);
    }
}

#define POSITIVE_INF 0x7ff0000000000000UL
#define POSITIVE_NAN 0x7ff8000000000000UL
#define SIGN 0x8000000000000000UL

/* Where a number ends, and what an unfinished end leaves. */
static void test_float_syntax(void)
{
    static const struct {
        const char *text;
        unsigned long bits;
        int used;
    } cases[] = {
        {"", 0, 0}, {" ", 0, 0}, {"+", 0, 0}, {".", 0, 0}, {"-.", 0, 0}, {".e1", 0, 0},
        {"e1", 0, 0}, {"x1", 0, 0}, {"i", 0, 0}, {"in", 0, 0}, {"n", 0, 0}, {"na(1)", 0, 0},
        {"\t\n +1", 0x3ff0000000000000UL, 5}, {"1 2", 0x3ff0000000000000UL, 1},
        {"1.x", 0x3ff0000000000000UL, 2}, {"1..", 0x3ff0000000000000UL, 2},
        {"1e", 0x3ff0000000000000UL, 1}, {"1e+", 0x3ff0000000000000UL, 1},
        {"1e-x", 0x3ff0000000000000UL, 1}, {"1.e", 0x3ff0000000000000UL, 2},
        {"1p3", 0x3ff0000000000000UL, 1}, {"1,5", 0x3ff0000000000000UL, 1},
        {"1f", 0x3ff0000000000000UL, 1}, {"01", 0x3ff0000000000000UL, 2},
        {"0x", 0, 1}, {"-0x", SIGN, 2}, {"0x.", 0, 1}, {"0xg", 0, 1}, {"0x.p1", 0, 1},
        {"0x1p", 0x3ff0000000000000UL, 3}, {"0x1p-", 0x3ff0000000000000UL, 3},
        {"0x1.e", 0x3ffe000000000000UL, 5}, {"0x1e1", 0x407e100000000000UL, 5},
        {"0x0x1", 0, 3}, {"00x1", 0, 2},
        {"inf", POSITIVE_INF, 3}, {"-INF", POSITIVE_INF | SIGN, 4},
        {"infinit", POSITIVE_INF, 3}, {"InFiNiTy!", POSITIVE_INF, 8},
        {"infinityy", POSITIVE_INF, 8}, {"nan", POSITIVE_NAN, 3}, {"NaN", POSITIVE_NAN, 3},
        {"-nan", POSITIVE_NAN | SIGN, 4}, {"nan(", POSITIVE_NAN, 3},
        {"nan(a_9)x", POSITIVE_NAN, 8}, {"nan()", POSITIVE_NAN, 5},
        {"nan(a-9)", POSITIVE_NAN, 3}, {"nano", POSITIVE_NAN, 3},
    };

    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        char *end = NULL;
        char what[64];

        (void)snprintf(what, sizeof what, "strtod(\"%s\") stops in the right place",
                       cases[i].text);
        errno = 0;
        expect(bits_of(strtod(cases[i].text, &end)) == cases[i].bits &&
               end == cases[i].text + cases[i].used && errno == 0, what);
    }
    expect(bits_of(atof(" -2.5abc")) == 0xc004000000000000UL && atof("x") == 0, "atof");
}

/* A number with a million digits, and one whose exponent makes up for a million zeros. */
static void test_long_numbers(void)
{
    enum { DIGITS = 1000000 };
    char *text = malloc(DIGITS + 32);
    char *end;

    if (text == NULL) {
        expect(libc_test_malloc_limited, "memory for the long numbers");
        return;
    }
    memset(text, '0', DIGITS);
    text[0] = '1';
    strcpy(text + DIGITS, "e-999999");
    errno = 0;
    expect(strtod(text, &end) == 1 && *end == '\0' && errno == 0,
           "strtod of a million digits with a negative exponent");
    text[0] = '.';
    strcpy(text + DIGITS, "125e1000001");
    expect(strtod(text, &end) == 12.5 && *end == '\0' && errno == 0,
           "strtod of a million zeros behind the point with a large exponent");
    memset(text, '9', DIGITS);
    text[1] = '.';
    text[DIGITS] = '\0';
    expect(strtod(text, &end) == 10 && *end == '\0' && errno == 0,
           "strtod rounds a million nines up");
    free(text);
}

void test_numbers(void)
{
    test_signed();
    test_unsigned();
    test_inttypes();
    test_float_values();
    test_float_syntax();
    test_long_numbers();
}
