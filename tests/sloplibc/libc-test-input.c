/*
 * Input and files in stdio (sloplibc-004): fgets, getline, ungetc, positions, setvbuf,
 * fdopen, remove, perror and the scanf family. The files are in the current directory.
 */

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "libc-test.h"

#define FILE_I "slop-input-a"

/* A new file with this content, open for reading and writing at its start. */
static FILE *file_with(const char *data, size_t n)
{
    FILE *f = fopen(FILE_I, "w+");

    if (f == NULL || fwrite(data, 1, n, f) != n || fseek(f, 0, SEEK_SET) != 0) {
        expect(0, "prepare the input file");
        _exit(1);
    }
    return f;
}

static long size_of(const char *path)
{
    struct stat st;

    return stat(path, &st) == 0 ? (long)st.st_size : -1;
}

static void test_fgets(void)
{
    static const char data[] = "one\n\nthree\0x\nlast";
    char line[8];
    FILE *f = file_with(data, sizeof data - 1);

    expect(fgets(line, sizeof line, f) == line && strcmp(line, "one\n") == 0,
           "fgets keeps the newline");
    expect(fgets(line, 1, f) == line && line[0] == '\0', "fgets with room for no byte");
    errno = 0;
    expect(fgets(line, 0, f) == NULL && !ferror(f) && !feof(f), "fgets with size 0 reads nothing");
    expect(fgets(line, sizeof line, f) == line && strcmp(line, "\n") == 0, "fgets of an empty line");
    expect(fgets(line, 4, f) == line && strcmp(line, "thr") == 0, "fgets stops at its size");
    expect(fgets(line, sizeof line, f) == line && memcmp(line, "ee\0x\n", 6) == 0,
           "fgets reads over a NUL");
    expect(fgets(line, sizeof line, f) == line && strcmp(line, "last") == 0 && feof(f),
           "fgets returns a last line without a newline");
    strcpy(line, "keep");
    expect(fgets(line, sizeof line, f) == NULL && strcmp(line, "keep") == 0 && !ferror(f),
           "fgets at the end changes nothing");
    expect(fclose(f) == 0, "close after fgets");

    f = fopen(".", "r");
    if (f == NULL) {
        expect(0, "open a directory for reading");
        return;
    }
    errno = 0;
    expect(fgets(line, sizeof line, f) == NULL && ferror(f) && !feof(f) && errno == EISDIR,
           "fgets reports a read error");
    expect(ungetc('a', f) == 'a' && fgets(line, sizeof line, f) == NULL,
           "fgets does not return what an error cut off");
    expect(fclose(f) == 0, "close the directory");
}

static void test_getline(void)
{
    enum { LONG = 20000 };
    static char data[LONG + 8];
    char *line = NULL;
    size_t size = 77; /* must be ignored for NULL */

    memset(data, 'x', LONG);
    memcpy(data + LONG, "\na:b\nend", 8);
    FILE *f = file_with(data, sizeof data);

    expect(getline(&line, &size, f) == LONG + 1 && size > LONG + 1 && line[LONG] == '\n' &&
           line[LONG + 1] == '\0' && memcmp(line, data, LONG) == 0, "getline of a long line");
    char *before = line;
    expect(getdelim(&line, &size, ':', f) == 2 && strcmp(line, "a:") == 0 && line == before,
           "getdelim uses the memory again");
    expect(getline(&line, &size, f) == 2 && strcmp(line, "b\n") == 0, "getline of the rest");
    expect(getline(&line, &size, f) == 3 && strcmp(line, "end") == 0 && feof(f),
           "getline of a last line without a newline");
    expect(getline(&line, &size, f) == -1 && !ferror(f), "getline at the end of the file");
    errno = 0;
    expect(getline(NULL, &size, f) == -1 && errno == EINVAL && ferror(f),
           "getline without a pointer");
    free(line);
    expect(fclose(f) == 0, "close after getline");

    /* The NUL needs room too when a line just fills the memory. */
    for (size_t n = 60; n < 260; n++) {
        size = 64;
        line = malloc(size);
        f = file_with(data, n);
        expect(getline(&line, &size, f) == (ssize_t)n && size > n && line[n] == '\0',
               "getline of a line of every length");
        free(line);
        expect(fclose(f) == 0, "close after a line");
    }
}

static void test_ungetc(void)
{
    static char block[3 * BUFSIZ];
    char data[16];
    FILE *f = file_with("abc", 3);

    expect(ungetc('Z', f) == 'Z' && fgetc(f) == 'Z' && fgetc(f) == 'a', "ungetc before a read");
    expect(ungetc(EOF, f) == EOF && fgetc(f) == 'b', "ungetc of EOF does nothing");
    expect(ungetc(0x1ff, f) == 0xff && ungetc('1', f) == '1' && ungetc('2', f) == '2' &&
           fread(data, 1, sizeof data, f) == 4 && memcmp(data, "21\xff" "c", 4) == 0,
           "ungetc of several bytes, the last first");
    expect(feof(f) && ungetc('e', f) == 'e' && !feof(f) && fgetc(f) == 'e' && fgetc(f) == EOF,
           "ungetc clears the end-of-file indicator");
    expect(ungetc('q', f) == 'q' && ftell(f) == 2 && fseek(f, 1, SEEK_SET) == 0 &&
           fgetc(f) == 'b', "ungetc moves the position back, fseek forgets the byte");
    expect(fseek(f, 0, SEEK_SET) == 0 && ungetc('q', f) == 'q' && ftell(f) == 0,
           "ftell never gives a position before the file");
    expect(fclose(f) == 0 && size_of(FILE_I) == 3, "ungetc does not change the file");

    /* The next byte is known only after a whole new block was read into the buffer. */
    memset(block, '7', sizeof block);
    block[BUFSIZ - 1] = ' ';
    f = file_with(block, sizeof block);
    int width = 0;
    expect(fread(data, 1, 1, f) == 1 && fscanf(f, "%*[7]%n", &width) == 0 && width == BUFSIZ - 2 &&
           fscanf(f, "%*[ ]") == 0 && ungetc('x', f) == 'x' && fgetc(f) == 'x' &&
           fgetc(f) == '7', "ungetc after scanf looked at a new block");
    expect(fclose(f) == 0, "close after ungetc");

    f = fopen(FILE_I, "w");
    if (f == NULL)
        return;
    errno = 0;
    expect(ungetc('a', f) == EOF && errno == EBADF, "ungetc on a stream for writing");
    expect(fclose(f) == 0, "close the stream for writing");
}

static void test_positions(void)
{
    static int fds[2]; /* static: GCC's analyzer loses track of it across fdopen */
    fpos_t mark;
    char data[8] = "";
    FILE *f = file_with("0123456789", 10);

    expect(ftell(f) == 0 && fgetc(f) == '0' && ftell(f) == 1 && fgetpos(f, &mark) == 0,
           "ftell counts what was read, not what is in the buffer");
    expect(fseek(f, 3, SEEK_CUR) == 0 && fgetc(f) == '4', "fseek from the reader's position");
    expect(fseek(f, -2, SEEK_END) == 0 && fgetc(f) == '8' && fgetc(f) == '9' &&
           fgetc(f) == EOF && fsetpos(f, &mark) == 0 && !feof(f) && fgetc(f) == '1',
           "fseek from the end, and fsetpos clears the end-of-file indicator");
    errno = 0;
    expect(fseek(f, -1, SEEK_SET) == -1 && errno == EINVAL && fgetc(f) == '2',
           "a failed fseek leaves the stream as it was");
    errno = 0;
    expect(fseek(f, 0, 3) == -1 && errno == EINVAL, "fseek refuses an unknown origin");
    errno = 0;
    expect(fseek(f, LONG_MIN, SEEK_CUR) == -1 && errno == EOVERFLOW, "fseek beyond every offset");
    expect(fseek(f, 2, SEEK_SET) == 0 && fputs("ab", f) == 0 && ftell(f) == 4 &&
           fseek(f, 0, SEEK_CUR) == 0 && fgetc(f) == '4' && fseek(f, 12, SEEK_SET) == 0 &&
           fputc('z', f) == 'z', "write, seek and read in turn");
    errno = 0;
    rewind(f);
    expect(errno == 0 && fread(data, 1, 5, f) == 5 && memcmp(data, "01ab4", 5) == 0, "rewind");
    expect(fclose(f) == 0 && size_of(FILE_I) == 13, "a seek beyond the end leaves a hole");

    f = fopen(FILE_I, "r");
    if (f == NULL)
        return;
    errno = 0;
    expect(fputc('a', f) == EOF && ferror(f), "a write to a stream for reading sets the indicator");
    rewind(f);
    expect(!ferror(f), "rewind clears the error indicator");
    expect(fclose(f) == 0, "close after rewind");

    f = fopen(FILE_I, "a");
    if (f == NULL)
        return;
    expect(ftell(f) == 13 && fputs("end", f) == 0 && ftell(f) == 16, "ftell of an appending stream");
    expect(fclose(f) == 0, "close the appending stream");

    if (pipe(fds) != 0 || (f = fdopen(fds[0], "r")) == NULL)
        return;
    expect(write(fds[1], "xy", 2) == 2 && fgetc(f) == 'x', "read from a pipe");
    errno = 0;
    expect(ftell(f) == -1 && errno == ESPIPE && fseek(f, 0, SEEK_CUR) == -1 && fgetc(f) == 'y',
           "a pipe has no position, and nothing is lost");
    expect(fclose(f) == 0 && close(fds[1]) == 0, "close the pipe");
}

static void test_setvbuf(void)
{
    static char array[8];
    FILE *f = fopen(FILE_I, "w");

    if (f == NULL) {
        expect(0, "open a file for setvbuf");
        return;
    }
    errno = 0;
    expect(setvbuf(f, NULL, 3, 0) != 0 && errno == EINVAL, "setvbuf refuses an unknown mode");
    expect(setvbuf(f, array, _IOFBF, sizeof array) == 0 && fputs("abcdefg", f) == 0 &&
           size_of(FILE_I) == 0 && memcmp(array, "abcdefg", 7) == 0, "setvbuf with an array");
    errno = 0;
    expect(setvbuf(f, NULL, _IONBF, 0) != 0 && errno == EINVAL && fputs("hi", f) == 0 &&
           size_of(FILE_I) == 7, "setvbuf refuses to lose data");
    expect(fclose(f) == 0 && size_of(FILE_I) == 9, "fclose writes the array");

    f = fopen(FILE_I, "w");
    if (f == NULL)
        return;
    setbuf(f, NULL);
    expect(fputc('a', f) == 'a' && size_of(FILE_I) == 1, "an unbuffered stream writes at once");
    expect(setvbuf(f, NULL, _IOLBF, 0) == 0 && fputs("b", f) == 0 && size_of(FILE_I) == 1 &&
           fputs("c\nd", f) == 0 && size_of(FILE_I) == 5, "a line-buffered file");
    expect(fclose(f) == 0, "close after setvbuf");

    f = fopen(FILE_I, "r");
    if (f == NULL)
        return;
    expect(setvbuf(f, NULL, _IONBF, 0) == 0 && fgetc(f) == 'a' && lseek(fileno(f), 0, SEEK_CUR) == 1,
           "an unbuffered stream reads only what is asked for");
    expect(ungetc('x', f) == 'x' && fgets(array, sizeof array, f) != NULL &&
           strcmp(array, "xbc\n") == 0 && lseek(fileno(f), 0, SEEK_CUR) == 4 && fgetc(f) == 'd',
           "ungetc and fgets on an unbuffered stream");
    expect(fclose(f) == 0, "close the unbuffered stream");
}

static void test_fdopen(void)
{
    int fd = open(FILE_I, O_RDONLY | O_CREAT | O_TRUNC, 0600);

    errno = 0;
    expect(fdopen(-1, "r") == NULL && errno == EBADF, "fdopen of no descriptor");
    errno = 0;
    expect(fdopen(fd, "q") == NULL && errno == EINVAL, "fdopen with an unknown mode");
    errno = 0;
    expect(fdopen(fd, "r+") == NULL && errno == EINVAL && fdopen(fd, "a") == NULL,
           "fdopen refuses what the descriptor cannot do");
    expect(close(fd) == 0, "a refused descriptor stays open");

    fd = open(FILE_I, O_RDWR);
    if (fd < 0) {
        expect(0, "open the file for fdopen");
        return;
    }
    expect(write(fd, "123", 3) == 3 && lseek(fd, 0, SEEK_SET) == 0, "write to the descriptor");
    FILE *f = fdopen(fd, "a");
    if (f == NULL) {
        expect(0, "fdopen for appending");
        return;
    }
    expect(fileno(f) == fd && (fcntl(fd, F_GETFL) & O_APPEND) && (fcntl(fd, F_GETFD) & FD_CLOEXEC) == 0,
           "fdopen sets O_APPEND and leaves FD_CLOEXEC");
    expect(fputs("4", f) == 0 && fclose(f) == 0 && size_of(FILE_I) == 4 && close(fd) == -1,
           "fdopen appends, and fclose closes the descriptor");
}

static void test_remove(void)
{
    expect(remove(FILE_I) == 0 && size_of(FILE_I) == -1, "remove a file");
    errno = 0;
    expect(remove(FILE_I) == -1 && errno == ENOENT, "remove of a missing file");
    expect(mkdir("slop-input-d", 0700) == 0 && mkdir("slop-input-d/in", 0700) == 0,
           "make directories to remove");
    errno = 0;
    expect(remove("slop-input-d") == -1 && errno == ENOTEMPTY, "remove of a full directory");
    expect(remove("slop-input-d/in") == 0 && remove("slop-input-d") == 0, "remove a directory");
}

static void test_perror(void)
{
    static int fds[2];
    static int saved, replaced;
    char text[128] = "";

    saved = fcntl(2, F_DUPFD_CLOEXEC, 10);
    if (saved < 0 || pipe(fds) != 0 || (replaced = dup2(fds[1], 2)) != 2) {
        expect(0, "redirect stderr");
        return;
    }
    errno = ENOENT;
    perror("name");
    errno = EPERM;
    perror("");
    perror(NULL);
    ssize_t n = read(fds[0], text, sizeof text - 1);
    /* A buffered stderr writes only when it is told to. */
    int before = setvbuf(stderr, NULL, _IOFBF, 0) == 0 && fputs("later\n", stderr) == 0 &&
                 fcntl(fds[0], F_SETFL, O_NONBLOCK) == 0 && read(fds[0], text + 100, 10) == -1;
    int after = fflush(stderr) == 0 && read(fds[0], text + 100, 10) == 6 &&
                setvbuf(stderr, NULL, _IONBF, 0) == 0;
    replaced = dup2(saved, 2);
    int restored = replaced == 2 && close(saved) == 0 && close(fds[0]) == 0 &&
                   close(fds[1]) == 0;
    text[n > 0 ? n : 0] = '\0';
    expect(restored && strcmp(text, "name: No such file or directory\nOperation not permitted\n"
                                    "Operation not permitted\n") == 0, "perror");
    expect(before && after, "setvbuf gives stderr a buffer");
}

static void test_scanf_values(void)
{
    int i = 0, j = 0, k = 0;
    unsigned int u = 0;
    signed char tiny = 0;
    short s = 0;
    long l = 0;
    long long ll = 0;
    size_t z = 0;
    float f = 0;
    double d = 0;
    void *p = NULL;
    char a[16] = "", b[16] = "";

    expect(sscanf(" 12 -7+3", "%d%d%d", &i, &j, &k) == 3 && i == 12 && j == -7 && k == 3,
           "scanf of numbers without a space between");
    expect(sscanf("0x1f 017 9", "%i%i%i", &i, &j, &k) == 3 && i == 31 && j == 15 && k == 9,
           "scanf %i finds the base");
    expect(sscanf("ff 0XA -1", "%x%x%x", &u, (unsigned *)&i, (unsigned *)&j) == 3 && u == 255 &&
           i == 10 && j == -1, "scanf %x");
    expect(sscanf("-128 -32768 -9223372036854775808 9223372036854775807 42", "%hhd%hd%ld%lld%zu",
                  &tiny, &s, &l, &ll, &z) == 5 && tiny == -128 && s == -32768 && l == LONG_MIN &&
           ll == LLONG_MAX && z == 42, "scanf with every length");
    expect(sscanf("12345678", "%3d%2d%n", &i, &j, &k) == 2 && i == 123 && j == 45 && k == 5,
           "scanf with widths, and %n");
    expect(sscanf("1.5e1 0x1p-1", "%f%lf", &f, &d) == 2 && f == 15.0F && d == 0.5,
           "scanf of float and double");
    expect(sscanf("-inf nan", "%lf%f", &d, &f) == 2 && d < 0 && d == 2 * d && f != f,
           "scanf of infinity and NaN");
    expect(sscanf("  key = some value", "%15[a-z] = %15[^\n]", a, b) == 0 &&
           sscanf("key = some value", "%15[a-z] = %15[^\n]", a, b) == 2 &&
           strcmp(a, "key") == 0 && strcmp(b, "some value") == 0,
           "scanf of a set, which does not skip spaces");
    expect(sscanf("]-^x", "%15[]^-]%c", a, b) == 2 && strcmp(a, "]-^") == 0 && b[0] == 'x',
           "scanf with ']' and '-' in a set");
    memset(a, '#', sizeof a);
    expect(sscanf("  word xy", "%3s%2c %*c%c", a, b, b + 2) == 3 && memcmp(a, "wor\0#", 5) == 0 &&
           memcmp(b, "d ", 2) == 0, "scanf %s ends with a NUL, %c does not");
    expect(sscanf("50%x", "%d%%%c", &i, a) == 2 && i == 50 && a[0] == 'x', "scanf %%");
    char text[32];
    (void)snprintf(text, sizeof text, "%p", (void *)&i);
    expect(sscanf(text, "%p", &p) == 1 && p == (void *)&i, "scanf reads what printf %p wrote");
}

/* What ends a scan, and with which result. */
static void test_scanf_ends(void)
{
    static const struct {
        const char *text;
        const char *format; /* for two int or two double */
        int result;
    } ints[] = {
        {"", "%d%d", EOF},     {"  ", "%d%d", EOF},   {"x", "%d%d", 0},      {"1", "%d%d", 1},
        {"1 x", "%d%d", 1},    {"-", "%d%d", 0},      {"+ 1", "%d%d", 0},    {"1,2", "%d,%d", 2},
        {"1 ,2", "%d,%d", 1},  {"1 , 2", "%d ,%d", 2}, {"0x", "%x%x", 0},    {"0xg", "%x%x", 0},
        {"0x1", "%2x%d", 0},   {"08", "%i%i", 2},     {"", "", 0},           {"", " ", 0},
        {"", "a", EOF},        {"b", "a", 0},         {"1", "%*d%d", 0},     {"", "%*d%d", EOF},
        {"", "%n%d", 0},       {"x", "x%n", 0},       {"", "%d%n", EOF},
    };
    static const struct {
        const char *text;
        int result;
    } floats[] = {
        {"1 2", 2}, {"100ergs", 0}, {"1e+", 0}, {"1.5.5", 2}, {".", 0}, {"infi", 0}, {"nan(1", 0},
        {"nan(1)2", 2}, {"0x.8p1 0x", 1}, {"1e400", 0}, {"-1e400", 0}, {"1e-400 1", 2},
    };
    int a = 0, b = 0;
    double x = 0, y = 0;

    for (size_t i = 0; i < sizeof ints / sizeof ints[0]; i++) {
        char what[64];

        (void)snprintf(what, sizeof what, "sscanf(\"%s\", \"%s\")", ints[i].text, ints[i].format);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
        expect(sscanf(ints[i].text, ints[i].format, &a, &b) == ints[i].result, what);
#pragma GCC diagnostic pop
    }
    for (size_t i = 0; i < sizeof floats / sizeof floats[0]; i++) {
        char what[64];

        (void)snprintf(what, sizeof what, "sscanf(\"%s\", \"%%lf%%lf\")", floats[i].text);
        expect(sscanf(floats[i].text, "%lf%lf", &x, &y) == floats[i].result, what);
    }

    /* A number that does not fit is not stored. */
    unsigned char byte = 9;
    a = 5;
    errno = 0;
    expect(sscanf("2147483648", "%d", &a) == 0 && a == 5 && errno == ERANGE &&
           sscanf("-2147483649", "%d", &a) == 0 && sscanf("4294967296", "%x", (unsigned *)&a) == 0 &&
           sscanf("99999999999999999999", "%d", &a) == 0 && a == 5 &&
           sscanf("256", "%hhu", &byte) == 0 && byte == 9 &&
           sscanf("99999999999999999999 7", "%*d %d", &a) == 1 && a == 7,
           "scanf does not store a number that does not fit");

    /* So it is with %n. */
    char sevens[129];
    signed char tiny = 42;
    memset(sevens, '7', 128);
    sevens[128] = '\0';
    a = 5;
    b = -1;
    errno = 0;
    expect(sscanf(sevens, "%1d%*127c%hhn%n", &a, &tiny, &b) == 1 && a == 7 && tiny == 42 && b == -1 &&
           errno == ERANGE, "scanf does not store 128 with %hhn");
    errno = 0;
    expect(sscanf(sevens + 1, "%1d%*126c%hhn%n", &a, &tiny, &b) == 1 && tiny == 127 && b == 127 &&
           errno == 0, "scanf stores 127 with %hhn");
}

/* Nothing is read and nothing is stored with a format that is not supported. */
static void test_scanf_refused(void)
{
    static const char *const formats[] = {
        "%d%", "%d%q", "%d%0d", "%d%Lf", "%d%ls", "%d%lc", "%d%l[a]", "%d%ms", "%d%hf", "%d%[a",
        "%d%[", "%d%[]", "%d%[z-a]", "%d%*n", "%d%3n", "%d%*%", "%d%3%", "%1$d", "%d%99999999999d",
        "%d%-3d", "%d%hhhd", "%d%*", "%d%5",
    };
    FILE *f = file_with("12 34", 5);
    int a = 5;

    for (size_t i = 0; i < sizeof formats / sizeof formats[0]; i++) {
        void *none = NULL;

        errno = 0;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
        expect(fscanf(f, formats[i], &a, none) == EOF && errno == EINVAL && a == 5 && !ferror(f),
               formats[i]);
#pragma GCC diagnostic pop
    }
    expect(fscanf(f, "%d", &a) == 1 && a == 12, "a refused format reads nothing");
    expect(fclose(f) == 0, "close after the refused formats");
}

/* A directory as a stream: the text is there, and then every read fails. */
static void scan_before_error(const char *text, const char *format, int result, int first)
{
    FILE *f = fopen(".", "r");
    int a = 42;
    int b = 43;
    char what[64];

    if (f == NULL)
        return;
    for (size_t i = strlen(text); i > 0; i--)
        expect(ungetc(text[i - 1], f) == text[i - 1], "a byte before the read error");
    errno = 0;
    (void)snprintf(what, sizeof what, "fscanf \"%s\" of \"%s\" and a read error", format, text);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
    expect(fscanf(f, format, &a, &b) == result && a == first && b == 43 && ferror(f) && errno == EISDIR,
           what);
#pragma GCC diagnostic pop
    expect(fclose(f) == 0, "close the directory after fscanf");
}

static void test_scanf_stream(void)
{
    char name[8] = "";
    int number = 0;
    int count = 0;
    long sum = 0;
    FILE *f = file_with("a 1\nb x\nc 3", 11);

    expect(fscanf(f, "%7s %d", name, &number) == 2 && fscanf(f, "%7s %d", name, &number) == 1 &&
           name[0] == 'b' && fgetc(f) == 'x', "fscanf leaves the byte that does not match");
    expect(fscanf(f, "%7s %d", name, &number) == 2 && number == 3 && feof(f) &&
           fscanf(f, "%7s", name) == EOF && !ferror(f), "fscanf at the end of the file");
    expect(fclose(f) == 0, "close after fscanf");

    /* Numbers over the edges of several blocks. */
    f = fopen(FILE_I, "w+");
    if (f == NULL)
        return;
    for (int i = 0; i < 5000; i++)
        (void)fprintf(f, "%d\n", i * 7);
    rewind(f);
    while (fscanf(f, "%d", &number) == 1) {
        sum += number == count * 7;
        count++;
    }
    expect(count == 5000 && sum == 5000 && feof(f), "fscanf of 5000 numbers");
    expect(fclose(f) == 0, "close after the numbers");

    scan_before_error("5", "%1d%d", 1, 5);
    scan_before_error("5", "%d%d", 1, 5);
    scan_before_error("5", "%*1d%d", 0, 42);
    scan_before_error("", "%d%d", EOF, 42);
    scan_before_error("  ", "%d%d", EOF, 42);
    scan_before_error("-", "%d%d", EOF, 42);
    scan_before_error("5-", "%1d%d", 1, 5);

    /* A byte that does not match is no read error, also if there was one before. */
    f = fopen(".", "r");
    if (f == NULL)
        return;
    expect(fscanf(f, "%d", &number) == EOF && ferror(f) && ungetc('x', f) == 'x' &&
           fscanf(f, "%d", &number) == 0 && fgetc(f) == 'x', "fscanf after an older read error");
    expect(fclose(f) == 0, "close the directory");
}

void test_input(void)
{
    test_fgets();
    test_getline();
    test_ungetc();
    test_positions();
    test_setvbuf();
    test_fdopen();
    test_scanf_values();
    test_scanf_ends();
    test_scanf_refused();
    test_scanf_stream();
    test_remove();
    test_perror();
}
