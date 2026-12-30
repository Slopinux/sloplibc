/*
 * The same generated calls for two C libraries (make compare-host): scripts/tests/compare-host.sh
 * builds this file once with sloplibc and once with the C library of this computer, and
 * compares what the two programs print. It uses only the standard headers.
 *
 * usage: compare-host TOPIC SEED COUNT
 */

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned long state;

/* xorshift64 (Marsaglia, 2003): the libraries' own generators differ. */
static unsigned long next(void)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

static unsigned int below(unsigned int n)
{
    return (unsigned int)((next() >> 20) % n);
}

static const char *pick(const char *const *list, unsigned int n)
{
    return list[below(n)];
}
#define PICK(list) pick(list, sizeof(list) / sizeof(list)[0])

static unsigned long double_bits(double value)
{
    unsigned long bits;

    memcpy(&bits, &value, sizeof bits);
    /* The bits of a NaN beyond its sign may differ. */
    return value != value ? bits & 0xfff8000000000000UL : bits;
}

static const char *const spaces[] = {"", "", "", " ", "\t ", "\n", "  \v\f\r"};
static const char *const signs[] = {"", "", "", "-", "+", "-", "+-"};
static const char *const tails[] = {"", "", " ", "x", ".", "e", "p1", "-", "0", ",5", "z", "_"};

static void append(char *text, const char *more)
{
    strcpy(text + strlen(text), more);
}

static void append_digits(char *text, unsigned int count, const char *digits)
{
    size_t n = strlen(text);
    unsigned int base = (unsigned int)strlen(digits);

    while (count-- > 0)
        text[n++] = digits[below(base)];
    text[n] = '\0';
}

static void integer_text(char *text)
{
    static const char *const prefixes[] = {"", "", "", "0", "0x", "0X", "00", "0x0"};
    static const char *const digits[] = {"0123456789", "01", "01234567", "0123456789abcdefABCDEF",
                                         "0123456789xyzXYZ"};
    static const char *const edges[] = {
        "9223372036854775807", "9223372036854775808", "18446744073709551615", "18446744073709551616",
        "2147483647", "2147483648", "4294967295", "4294967296", "7fffffffffffffff",
        "8000000000000000", "ffffffffffffffff", "10000000000000000", "777777777777777777777",
        "1777777777777777777777", "2000000000000000000000", "0", "127", "128", "255", "256",
        "32767", "32768", "65535", "65536"};

    text[0] = '\0';
    append(text, PICK(spaces));
    append(text, PICK(signs));
    append(text, PICK(prefixes));
    if (below(3) == 0)
        append(text, PICK(edges));
    else
        append_digits(text, below(24), PICK(digits));
    append(text, PICK(tails));
}

static void float_text(char *text)
{
    static const char *const words[] = {"inf", "INF", "infinity", "Infinit", "infi", "in", "i", "nan",
                                        "NaN(", "nan()", "nan(12_x)", "nan(-)", "na", "nanx"};
    char number[64];
    int hex = below(4) == 0;
    const char *digits = hex ? "0123456789abcdefABCDEF" : "0123456789";

    text[0] = '\0';
    append(text, PICK(spaces));
    append(text, PICK(signs));
    if (below(12) == 0) {
        append(text, PICK(words));
        append(text, PICK(tails));
        return;
    }
    if (below(3) == 0) {
        /* A number as another double prints it, and sometimes one digit more. */
        double value;
        unsigned long bits = next();

        memcpy(&value, &bits, sizeof value);
        if (value == value && value < 1e300 && value > -1e300) {
            (void)snprintf(number, sizeof number, below(2) ? "%.17g" : "%.9g", value);
            append(text, number + (number[0] == '-'));
            return;
        }
    }
    if (hex)
        append(text, below(2) ? "0x" : "0X");
    if (below(6) == 0)
        append_digits(text, below(30), "0");
    append_digits(text, below(6) == 0 ? below(900) : below(22), digits);
    if (below(4) != 0)
        append(text, ".");
    if (below(6) == 0)
        append_digits(text, below(330), "0");
    append_digits(text, below(6) == 0 ? below(900) : below(22), digits);
    if (below(3) != 0) {
        append(text, hex ? (below(2) ? "p" : "P") : (below(2) ? "e" : "E"));
        append(text, PICK(signs));
        (void)snprintf(number, sizeof number, "%u", below(below(2) ? 400 : 1200));
        append(text, below(20) == 0 ? "" : number);
    }
    append(text, PICK(tails));
}

static void compare_numbers(void)
{
    static const int bases[] = {0, 0, 10, 10, 16, 16, 8, 2, 36, 7};
    char text[4096];
    char *end = NULL;
    int base = bases[below(sizeof bases / sizeof bases[0])];

    integer_text(text);
    errno = 0;
    long value = strtol(text, &end, base);
    printf("strtol [%s] %d: %ld %ld %d\n", text, base, value, end ? (long)(end - text) : -1L, errno);
    errno = 0;
    unsigned long positive = strtoul(text, &end, base);
    printf("strtoul: %lu %ld %d\n", positive, end ? (long)(end - text) : -1L, errno);

    float_text(text);
    errno = 0;
    double number = strtod(text, &end);
    printf("strtod [%s]: %016lx %ld %d\n", text, double_bits(number), (long)(end - text), errno);
    errno = 0;
    number = (double)strtof(text, &end);
    printf("strtof: %016lx %ld %d\n", double_bits(number), (long)(end - text), errno);
}

int main(int argc, char **argv)
{
    static const struct {
        const char *name;
        void (*run)(void);
    } topics[] = {
        {"numbers", compare_numbers},
    };

    if (argc != 4)
        return 2;
    state = strtoul(argv[2], NULL, 10) * 0x9e3779b97f4a7c15UL + 1;
    for (size_t i = 0; i < sizeof topics / sizeof topics[0]; i++) {
        if (strcmp(topics[i].name, argv[1]) != 0)
            continue;
        for (unsigned long n = strtoul(argv[3], NULL, 10); n > 0; n--)
            topics[i].run();
        return ferror(stdout) != 0;
    }
    return 2;
}
