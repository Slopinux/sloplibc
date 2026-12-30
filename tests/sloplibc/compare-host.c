/*
 * The same generated calls for two C libraries (make compare-host): scripts/tests/compare-host.sh
 * builds this file once with sloplibc and once with the C library of this computer, and
 * compares what the two programs print. It uses only the standard headers.
 *
 * usage: compare-host TOPIC SEED COUNT
 */

#include <errno.h>
#include <getopt.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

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

/* sscanf with one or two conversions; what is not stored shows the 0x5a bytes it had. */
static void compare_scanf(void)
{
    static const char *const formats[] = {
        "%d", "%i", "%u", "%x", "%o", "%X", "%hd", "%hhd", "%ld", "%lld", "%hu", "%hhu", "%lu", "%li",
        "%jd", "%zu", "%td", "%3d", "%1x", "%2i", "%3i", "%4i", "%5x", "%2x", "%p", "%f", "%e", "%g",
        "%a", "%lf", "%lg", "%5lf", "%3f", "%1lf", "%s", "%5s", "%c", "%2c", "%[abc0-9.]", "%[^ x]",
        "%4[^]]", "%[]x-]", "%[-+0-9]", "%*d", "%*s", "%*f", "%n", "%hhn", "%%", "x", " ", ",", "-", "0"};
    static const char *const words[] = {"%", " %", "%%", "x", "xx", ",", "abc", "a b c", "]x", " ", "\t", "-", "+-",
                                        "0x", "0xg", "-0x", "00", "0", "", "1e", "1e+", "1.e5x", ".", "0x.p1"};
    unsigned char first[2048];
    unsigned char second[2048];
    char text[4096];
    char format[64];

    text[0] = '\0';
    for (unsigned int n = below(3) + 1; n > 0; n--) {
        char piece[2048];

        if (below(4) == 0)
            strcpy(piece, PICK(words));
        else if (below(2))
            integer_text(piece);
        else
            float_text(piece);
        if (strlen(text) + strlen(piece) < 1900)
            append(text, piece);
    }
    format[0] = '\0';
    append(format, PICK(formats));
    if (below(3) == 0)
        append(format, " ");
    append(format, PICK(formats));
    memset(first, 0x5a, sizeof first);
    memset(second, 0x5a, sizeof second);
    errno = 0;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
    int ret = sscanf(text, format, first, second);
#pragma GCC diagnostic pop
    printf("sscanf [%s] [%s]: %d", text, format, ret);
    for (int i = 0; i < 16; i++)
        printf(" %02x%02x", first[i], second[i]);
    printf("\n");
}

static void compare_strings(void)
{
    char a[64] = "", b[64] = "", c[160] = "";
    const char *digits = below(2) ? "abAB_[" : "a\xc1\xe1z";
    size_t count = below(12);

    append_digits(a, below(12), digits);
    append_digits(b, below(5), digits);
    append(c, b);
    (void)strncat(c, a, count);
    const char *found = strpbrk(a, b);
    int order = strcasecmp(a, b);
    int counted = strncasecmp(a, b, count);
    printf("[%s] [%s] %zu: %zu %zu %ld %zu [%s] %d %d\n", a, b, count, strspn(a, b), strcspn(a, b),
           found != NULL ? (long)(found - a) : -1L, strnlen(a, count), c, (order > 0) - (order < 0),
           (counted > 0) - (counted < 0));
}

static void compare_times(void)
{
    char text[64] = "";
    struct tm tm = {.tm_sec = (int)below(62), .tm_min = (int)below(60), .tm_hour = (int)below(24),
                    .tm_mday = (int)below(32), .tm_mon = (int)below(14) - 1,
                    .tm_year = (int)below(12000) - 3000, .tm_wday = (int)below(9) - 1};
    time_t when = (time_t)(next() >> 27) - (1L << 36);

    /* A year that does not fit in the array: glibc writes more than the 26 bytes. */
    if (tm.tm_year > 9999 - 1900 || tm.tm_year < -999 - 1900)
        tm.tm_year = 0;
    printf("%s", asctime_r(&tm, text) != NULL ? text : "NULL\n");
    printf("%s", when < 253402300800 && ctime_r(&when, text) != NULL ? text : "NULL\n");
}

static void compare_options(void)
{
    static const char *const words[] = {"-a", "-b", "-c", "-ab", "-bx", "-cx", "-abc", "-z", "-az", "-", "--",
                                        "one", "two", "--all", "--al", "--file", "--file=x", "--fi",
                                        "--color", "--color=y", "--all=1", "--none", "--flag", "--="};
    static const char *const options[] = {"ab:c::", ":ab:c::", "+ab:c::", "-ab:c::", "+:ab:", "a"};
    static int flag;
    static const struct option longs[] = {
        {"all", no_argument, NULL, 'a'},         {"file", required_argument, NULL, 'f'},
        {"color", optional_argument, NULL, 'c'}, {"flag", no_argument, &flag, 7},
        {"filter", no_argument, NULL, 'F'},      {NULL, 0, NULL, 0}};
    char *argv[12] = {(char *)"prog"};
    int argc = 1 + (int)below(9);
    int use_longs = below(3) != 0;
    /* glibc's getopt moves operands unless there is a '+'. */
    const char *known = use_longs ? PICK(options) : below(2) ? "+ab:c::" : "+:ab:";
    int c;

    for (int i = 1; i < argc; i++)
        argv[i] = (char *)PICK(words);
    printf("%s", known);
    for (int i = 1; i < argc; i++)
        printf(" %s", argv[i]);
    opterr = 0;
    optind = 0;
    flag = 0;
    while ((c = use_longs ? getopt_long(argc, argv, known, longs, NULL) : getopt(argc, argv, known)) != -1)
        printf(" [%d %s %d]", c, optarg != NULL ? optarg : "-", c == '?' || c == ':' ? optopt : 0);
    printf(" %d %d", flag, optind);
    for (int i = 1; i < argc; i++)
        printf(" %s", argv[i]);
    printf("\n");
}

static float random_float(void)
{
    unsigned int bits = (unsigned int)(next() >> 32);
    float value;

    if (below(3) == 0)
        return (float)((int)below(4001) - 2000) / 8;
    memcpy(&value, &bits, sizeof value);
    return value;
}

static void compare_floats(void)
{
    float x = random_float(), y = random_float();

    printf("%016lx %016lx:", double_bits((double)x), double_bits((double)y));
    /* Which sign a new NaN has is not said anywhere. */
    const float results[] = {fabsf(x), copysignf(x, y), floorf(x), ceilf(x), truncf(x), roundf(x),
                             fmodf(x, y), sqrtf(x), fminf(x, y), fmaxf(x, y)};
    for (size_t i = 0; i < sizeof results / sizeof results[0]; i++)
        printf(" %016lx", results[i] == results[i] ? double_bits((double)results[i]) : 0x7ff8UL);
    printf("\n");
}

/* A stream on a file with random operations, against the other library's. */
#define STREAM_FILE "compare-host.tmp"

static void compare_streams(void)
{
    static const char *const modes[] = {"r", "r+", "w+", "a", "a+", "w"};
    static const int bufferings[] = {_IOFBF, _IOLBF, _IONBF};
    static char array[5000];
    char data[9000];
    const char *mode = PICK(modes);
    FILE *f = fopen(STREAM_FILE, "w");

    if (f == NULL)
        exit(1);
    size_t length = below(2) ? below(20) : below(sizeof data);
    for (size_t i = 0; i < length; i++)
        data[i] = below(12) == 0 ? '\n' : (char)('a' + below(26));
    if (fwrite(data, 1, length, f) != length || fclose(f) != 0)
        exit(1);

    f = fopen(STREAM_FILE, mode);
    if (f == NULL)
        exit(1);
    printf("open %s %zu\n", mode, length);
    if (below(2)) {
        int buffering = bufferings[below(3)];
        size_t size = 2 + below(below(2) ? 30 : sizeof array - 2);

        printf("setvbuf %d %zu: %d\n", buffering, size, setvbuf(f, array, buffering, size));
    }
    int can_read = strchr(mode, 'r') != NULL || strchr(mode, '+') != NULL;
    int can_write = strcmp(mode, "r") != 0;
    int last = 0; /* 1 after reading, 2 after writing: a change needs a seek between */

    for (int n = 0; n < 30; n++) {
        unsigned int count = below(below(2) ? 12 : 5000);
        char *s;
        int c;

        switch (below(12)) {
        case 0:
        case 1:
            if (!can_read || last == 2)
                break;
            count = (unsigned int)fread(data, 1, count, f);
            printf("fread %u %.*s\n", count, (int)count, data);
            last = 1;
            break;
        case 2:
        case 3:
            if (!can_read || last == 2)
                break;
            s = fgets(data, (int)count + 1, f);
            printf("fgets %u %s", count, s != NULL ? s : "NULL");
            last = 1;
            break;
        case 4:
            if (!can_read || last == 2)
                break;
            c = fgetc(f);
            printf("fgetc %d\n", c);
            last = 1;
            break;
        case 5:
            /* The same byte again: glibc 2.44 can free a wrong pointer after another one. */
            if (!can_read || last == 2 || (c = fgetc(f)) == EOF)
                break;
            printf("ungetc %d\n", ungetc(c, f));
            last = 1;
            break;
        case 6:
        case 7:
            if (!can_write || last == 1)
                break;
            for (unsigned int i = 0; i < count; i++)
                data[i] = below(12) == 0 ? '\n' : (char)('0' + below(10));
            printf("fwrite %zu\n", fwrite(data, 1, count, f));
            last = 2;
            break;
        case 8:
            c = fseek(f, (long)below(6000), SEEK_SET);
            printf("fseek set %d\n", c);
            last = 0;
            break;
        case 9:
            c = fseek(f, (long)below(200) - 100, below(2) ? SEEK_END : SEEK_CUR);
            printf("fseek %d\n", c);
            if (c == 0)
                last = 0;
            break;
        case 10:
            printf("ftell %ld\n", ftell(f));
            break;
        default:
            if (last != 1) {
                printf("fflush %d\n", fflush(f));
                last = 0;
            }
            break;
        }
        printf("%d%d\n", feof(f) != 0, ferror(f) != 0);
    }
    printf("fclose %d\n", fclose(f));
    f = fopen(STREAM_FILE, "r");
    if (f == NULL)
        exit(1);
    length = fread(data, 1, sizeof data, f);
    printf("file %zu %lx\n", length, length > 0 ? (unsigned long)(unsigned char)data[length / 2] : 0);
    for (size_t i = 0; i < length; i++)
        putchar(data[i] == '\0' ? '.' : data[i]);
    printf("\n");
    if (fclose(f) != 0 || remove(STREAM_FILE) != 0)
        exit(1);
}

int main(int argc, char **argv)
{
    static const struct {
        const char *name;
        void (*run)(void);
        unsigned long share; /* a longer round runs less often */
    } topics[] = {
        {"numbers", compare_numbers, 1},
        {"scanf", compare_scanf, 1},
        {"strings", compare_strings, 1},
        {"times", compare_times, 1},
        {"options", compare_options, 1},
        {"floats", compare_floats, 1},
        {"streams", compare_streams, 20},
    };

    if (argc != 4)
        return 2;
    if (setvbuf(stdout, NULL, _IOFBF, 0) != 0)
        return 1;
    state = strtoul(argv[2], NULL, 10) * 0x9e3779b97f4a7c15UL + 1;
    for (size_t i = 0; i < sizeof topics / sizeof topics[0]; i++) {
        if (strcmp(topics[i].name, argv[1]) != 0)
            continue;
        for (unsigned long n = strtoul(argv[3], NULL, 10) / topics[i].share; n > 0; n--)
            topics[i].run();
        return ferror(stdout) != 0;
    }
    return 2;
}
