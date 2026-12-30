/* assert, locale.h, wchar.h, getopt, the maths functions for float and mutexes (sloplibc-007). */

#include <assert.h>
#include <errno.h>
#include <getopt.h>
#include <limits.h>
#include <locale.h>
#include <math.h>
#include <pthread.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include <wchar.h>

#include "libc-test.h"

/* What a child writes to standard error while it runs. */
static int child_says(void (*run)(void), const char *want)
{
    static int fds[2], error; /* static: GCC's analyzer then leaves them alone */
    char text[256];
    size_t used = 0;
    ssize_t n;
    int status = 0;

    if (pipe(fds) != 0)
        return -1;
    pid_t child = fork();
    if (child == 0) {
        error = dup2(fds[1], 2);
        if (error == 2)
            run();
        _exit(0);
    }
    (void)close(fds[1]);
    while ((n = read(fds[0], text + used, sizeof text - 1 - used)) > 0)
        used += (size_t)n;
    (void)close(fds[0]);
    text[used] = '\0';
    if (child < 0 || waitpid(child, &status, 0) != child || strcmp(text, want) != 0)
        return -1;
    return status;
}

static volatile int zero;

static void fail_assert(void)
{
#line 1234 "place.c"
    assert(zero == 1);
}
#line 56 "tests/sloplibc/libc-test-rest.c"

#define NDEBUG
#include <assert.h>
static int without_assert(void)
{
    int calls = 0;

    assert(calls++ == 5);
    return calls;
}
#undef NDEBUG
#include <assert.h>

static void test_assert(void)
{
    static_assert(sizeof(int) == 4, "static_assert of assert.h");
    int status = child_says(fail_assert, "place.c:1234: fail_assert: assertion failed: zero == 1\n");

    assert(zero == 0);
    expect(status != -1 && WIFSIGNALED(status) && WTERMSIG(status) == SIGABRT, "a failed assert");
    expect(without_assert() == 0, "NDEBUG removes assert");
}

static void test_locale(void)
{
    const struct lconv *c = localeconv();

    expect(strcmp(setlocale(LC_ALL, NULL), "C") == 0 && strcmp(setlocale(LC_ALL, ""), "C") == 0 &&
           strcmp(setlocale(LC_TIME, "POSIX"), "C") == 0 && setlocale(LC_ALL, "pl_PL.UTF-8") == NULL &&
           setlocale(7, "C") == NULL && setlocale(-1, "C") == NULL, "setlocale knows only C");
    expect(strcmp(c->decimal_point, ".") == 0 && c->thousands_sep[0] == '\0' &&
           c->frac_digits == CHAR_MAX && c->int_curr_symbol[0] == '\0' &&
           c->int_n_sign_posn == CHAR_MAX, "localeconv");
}

static void test_wide(void)
{
    wchar_t text[8];

    expect(wcslen(L"") == 0 && wcslen(L"ab\u20ac") == 3 && wcscmp(wcscpy(text, L"ab"), L"ab") == 0 &&
           wcscmp(wcscat(text, L"cd"), L"abcd") == 0, "wcslen, wcscpy and wcscat");
    expect(wcscmp(L"a", L"b") < 0 && wcscmp(L"ab", L"a") > 0 && wcsncmp(L"abc", L"abd", 2) == 0 &&
           wcsncmp(L"abc", L"abd", 3) < 0 && wcsncmp(L"a\0x", L"a\0y", 3) == 0, "wcscmp and wcsncmp");
    wmemset(text, L'#', 8);
    expect(wcsncpy(text, L"xy", 4) == text && wmemcmp(text, L"xy\0\0#", 5) == 0 &&
           wcsncpy(text, L"xyz", 2) == text && text[2] == 0 && text[4] == L'#', "wcsncpy");
    const wchar_t *s = L"abcabd";
    expect(wcschr(s, L'b') == s + 1 && wcsrchr(s, L'b') == s + 4 && wcschr(s, 0) == s + 6 &&
           wcsrchr(s, 0) == s + 6 && wcschr(s, L'x') == NULL && wcsrchr(s, L'x') == NULL &&
           wmemchr(s, L'd', 5) == NULL && wmemchr(s, L'd', 6) == s + 5, "wcschr, wcsrchr and wmemchr");
    expect(wcsstr(s, L"abd") == s + 3 && wcsstr(s, L"") == s && wcsstr(s, L"abdx") == NULL &&
           wcsstr(L"", L"a") == NULL && wcsstr(L"", L"") != NULL, "wcsstr");
    (void)wmemcpy(text, L"12345", 6);
    expect(wmemmove(text + 1, text, 5) == text + 1 && wmemcmp(text, L"112345", 6) == 0, "wmemmove");
}

/* Runs getopt or getopt_long over a copy of words and describes what it did. */
static int flagged;
static const struct option longs[] = {
    {"all", no_argument, NULL, 'a'},      {"file", required_argument, NULL, 'f'},
    {"color", optional_argument, NULL, 'c'}, {"flag", no_argument, &flagged, 42},
    {"filter", required_argument, NULL, 'F'}, {NULL, 0, NULL, 0},
};

static const char *parse(const char *options, int use_longs, const char *const *words)
{
    static char text[256];
    char *argv[16];
    int argc = 0;
    int c;
    int n = 0;

    for (; words[argc] != NULL; argc++)
        argv[argc] = (char *)words[argc];
    argv[argc] = NULL;
    optind = 0;
    while ((c = use_longs ? getopt_long(argc, argv, options, longs, NULL)
                          : getopt(argc, argv, options)) != -1)
        n += snprintf(text + n, sizeof text - (size_t)n, "%d%s%s ", c, optarg != NULL ? "=" : "",
                      optarg != NULL ? optarg : c == '?' || c == ':' ? "!" : "");
    n += snprintf(text + n, sizeof text - (size_t)n, "|");
    for (int i = optind; i < argc; i++)
        n += snprintf(text + n, sizeof text - (size_t)n, " %s", argv[i]);
    return text;
}

#define WORDS(...) (const char *const[]){"prog", __VA_ARGS__, NULL}

static void print_errors(void)
{
    (void)parse("ab:", 1, WORDS("-x", "--fi", "--nope=3", "--all=1", "-b"));
}

/* Arrays that getopt must not write to, and a change to another one in the middle of a word. */
static void test_getopt_vectors(void)
{
    static char prog[] = "prog", a[] = "-a", ab[] = "-ab", c[] = "-c", data[] = "data";
    static char *const separate[] = {prog, a, data, NULL};
    static char *const first[] = {prog, ab, NULL};
    static char *const second[] = {prog, c, data, NULL};
    static char *const third[] = {prog, ab, data, NULL}; /* the same word at the same place */
    static char *const fourth[] = {prog, data, NULL};

    optind = 0;
    expect(getopt(3, separate, "a:") == 'a' && optarg == data && optind == 3 &&
           getopt(3, separate, "a:") == -1, "getopt with a separate argument in a read-only array");
    optind = 0;
    expect(getopt(2, first, "ab") == 'a' && optind == 1 && getopt(2, first, "ab") == 'b' && optind == 2 &&
           getopt(2, first, "ab") == -1, "getopt goes on in a word");
    optind = 1;
    expect(getopt(2, first, "ab") == 'a', "getopt starts again with optind 1");
    optind = 1;
    expect(getopt(3, second, "bc") == 'c' && optind == 2 && getopt(3, second, "bc") == -1 && optind == 2,
           "getopt with another argv in the middle of a word");
    optind = 1;
    expect(getopt(2, first, "ab") == 'a', "getopt with the first argv again");
    optind = 1;
    expect(getopt(3, third, "ab:") == 'a' && getopt(3, third, "ab:") == 'b' && optarg == data && optind == 3,
           "getopt with the same word in another argv");
    optind = 1;
    expect(getopt(2, first, "ab") == 'a', "getopt with the first argv once more");
    optind = 1;
    expect(getopt(2, fourth, "ab") == -1 && optind == 1, "getopt with an argv without options");
    optind = 1;
    expect(getopt(2, first, "ab") == 'a', "getopt before a shorter argv");
    optind = 1;
    expect(getopt(1, first, "ab") == -1 && optind == 1, "getopt does not look behind argc");
}

static void test_getopt(void)
{
    opterr = 0;
    /* 97 a, 98 b, 99 c, 63 ?, 58 : */
    expect(strcmp(parse("ab:c", 0, WORDS("-ac", "-bx", "-b", "-y", "-", "-a")), "97 99 98=x 98=-y | - -a") == 0,
           "getopt stops at the first operand");
    expect(strcmp(parse("ab:", 0, WORDS("-a", "--", "-b")), "97 | -b") == 0, "getopt stops at --");
    expect(strcmp(parse("ab:", 0, WORDS("-z:a", "-b")), "63! 63! 97 63! |") == 0 && optopt == 'b' &&
           strcmp(parse(":ab:", 0, WORDS("-zb")), "63! 58! |") == 0, "getopt reports errors");
    expect(strcmp(parse("ab:", 1, WORDS("one", "-a", "two", "-b", "x", "--file", "y", "three", "--",
                                        "-a")), "97 98=x 102=y | one two three -a") == 0,
           "getopt_long moves operands behind the options");
    expect(strcmp(parse("+ab:", 1, WORDS("-a", "one", "-a")), "97 | one -a") == 0 &&
           strcmp(parse("-ab:", 1, WORDS("one", "-a", "two")), "1=one 97 1=two |") == 0,
           "getopt_long with + and -");
    flagged = 0;
    expect(strcmp(parse("", 1, WORDS("--col", "--color=red", "--flag", "--file=", "--filt", "z")),
                  "99 99=red 0 102= 70=z |") == 0 && flagged == 42, "getopt_long with short names");
    expect(strcmp(parse("c::", 1, WORDS("-c", "x", "-cx")), "99 99=x | x") == 0,
           "an optional argument is in the same word");
    opterr = 1;
    expect(child_says(print_errors, "prog: unknown option -x\nprog: ambiguous option --fi\n"
                      "prog: unknown option --nope\nprog: option takes no argument: --all\n"
                      "prog: option needs an argument: -b\n") == 0, "the messages of getopt");
}

static int is_float(float x, unsigned int bits)
{
    unsigned int have;

    memcpy(&have, &x, sizeof have);
    return have == bits;
}

static void test_float_maths(void)
{
    static const union { unsigned int u; float f; } signaling = {0x7fa00000U};

    expect(is_float(fabsf(-0.0F), 0) && is_float(copysignf(2, -0.0F), 0xc0000000U) &&
           sqrtf(2.25F) == 1.5F && is_float(sqrtf(2), 0x3fb504f3U) && isnan(sqrtf(-1)),
           "fabsf, copysignf and sqrtf");
    expect(floorf(-1.5F) == -2 && ceilf(1.25F) == 2 && is_float(ceilf(-0.5F), 0x80000000U) &&
           truncf(-1.75F) == -1 && roundf(2.5F) == 3 && roundf(0.49999997F) == 0 &&
           floorf(1e30F) == 1e30F, "floorf, ceilf, truncf and roundf");
    expect(fmodf(5.5F, 2) == 1.5F && is_float(fmodf(-4, 2), 0x80000000U) && isnan(fmodf(1, 0)),
           "fmodf");
    expect(is_float(fminf(0.0F, -0.0F), 0x80000000U) && fmaxf(NAN, 3) == 3 && fminf(3, NAN) == 3 &&
           isnan(fmaxf(signaling.f, 3)) && fmaxf(-1, 2) == 2, "fminf and fmaxf");
    expect(M_PI == 4 * atan(1) && M_E == exp(1) && M_SQRT2 == sqrt(2) && M_PI_4 * 4 == M_PI &&
           M_LN2 == log(2) && M_LN10 == log(10), "the constants of math.h");
}

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static long shared;

static void *count_up(void *arg)
{
    for (int i = 0; i < 20000; i++) {
        if (pthread_mutex_lock(&mutex) != 0)
            return NULL;
        long now = *(volatile long *)&shared;
        *(volatile long *)&shared = now + 1;
        if (pthread_mutex_unlock(&mutex) != 0)
            return NULL;
    }
    return arg;
}

static void *try_foreign(void *arg)
{
    pthread_mutex_t *m = arg;

    return pthread_mutex_trylock(m) == EBUSY && pthread_mutex_unlock(m) == EPERM ? arg : NULL;
}

static int runs_well(void *(*run)(void *), void *arg, int threads)
{
    pthread_t ids[4];
    int good = 1;

    for (int i = 0; i < threads; i++)
        good &= pthread_create(&ids[i], NULL, run, arg) == 0;
    for (int i = 0; i < threads; i++) {
        void *result = NULL;

        good &= pthread_join(ids[i], &result) == 0 && result == arg;
    }
    return good;
}

static void test_mutexes(void)
{
    pthread_mutexattr_t attr;
    pthread_mutex_t m;
    int type = -1;

    shared = 0;
    expect(runs_well(count_up, &shared, 4) && shared == 80000, "a mutex protects a counter");
    expect(pthread_mutexattr_init(&attr) == 0 && pthread_mutexattr_gettype(&attr, &type) == 0 &&
           type == PTHREAD_MUTEX_DEFAULT && pthread_mutexattr_settype(&attr, 9) == EINVAL &&
           pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE) == 0, "mutex attributes");
    expect(pthread_mutex_init(&m, &attr) == 0 && pthread_mutex_lock(&m) == 0 &&
           pthread_mutex_lock(&m) == 0 && pthread_mutex_trylock(&m) == 0 &&
           pthread_mutex_unlock(&m) == 0 && pthread_mutex_unlock(&m) == 0 &&
           runs_well(try_foreign, &m, 1) && pthread_mutex_destroy(&m) == EBUSY &&
           pthread_mutex_unlock(&m) == 0 && pthread_mutex_unlock(&m) == EPERM &&
           pthread_mutex_destroy(&m) == 0, "a recursive mutex counts");
    expect(pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_ERRORCHECK) == 0 &&
           pthread_mutex_init(&m, &attr) == 0 && pthread_mutexattr_destroy(&attr) == 0 &&
           pthread_mutex_lock(&m) == 0 && pthread_mutex_lock(&m) == EDEADLK &&
           pthread_mutex_trylock(&m) == EBUSY && pthread_mutex_unlock(&m) == 0 &&
           pthread_mutex_destroy(&m) == 0, "an error-checking mutex");
    expect(pthread_mutex_init(&m, NULL) == 0 && pthread_mutex_trylock(&m) == 0 &&
           pthread_mutex_trylock(&m) == EBUSY && pthread_mutex_unlock(&m) == 0 &&
           pthread_mutex_unlock(&m) == EPERM, "a normal mutex");
}

void test_rest(void)
{
    test_assert();
    test_locale();
    test_wide();
    test_getopt();
    test_getopt_vectors();
    test_float_maths();
    test_mutexes();
}
