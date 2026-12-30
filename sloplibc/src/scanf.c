/*
 * The scanf family (C17 7.21.6.2), sloplibc-004. The whole format is checked before anything
 * is read. The input is looked at one byte at a time and a byte is taken only if it belongs
 * to the item, so nothing has to be pushed back.
 */

#include <errno.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>

#include "number-text.h"
#include "printf-impl.h" /* enum length */
#include "stdio-impl.h"

/* A stream, or a string if f is NULL. */
struct source {
    FILE *f;
    const unsigned char *s;
    size_t taken;
};

struct conversion {
    int discard;                /* '*' */
    int width;                  /* 0: none */
    enum length length;
    char conv;
    unsigned char set[32];      /* one bit for each byte that %[ takes */
};

static int peek(struct source *in)
{
    if (in->f != NULL)
        return slop_stdio_fill(in->f) ? in->f->buf[in->f->pos] : EOF;
    return in->s != NULL && *in->s != '\0' ? *in->s : EOF;
}

static void take(struct source *in)
{
    if (in->f == NULL)
        in->s++;
    else
        in->f->pos++;
    in->taken++;
}

static void skip_spaces(struct source *in)
{
    while (slop_is_space(peek(in)))
        take(in);
}

/* The set of %[, from behind the '['. -1 if it has no end or a range is backwards. */
static int parse_set(const char **format, unsigned char set[32])
{
    const unsigned char *p = (const unsigned char *)*format;
    int invert = *p == '^';
    const unsigned char *first;

    for (int i = 0; i < 32; i++)
        set[i] = 0;
    p += invert;
    /* A ']' or '-' at the start, and a '-' at the end, stand for themselves. */
    for (first = p; *p != ']' || p == first; p++) {
        unsigned int from = *p;
        unsigned int to = from;

        if (*p == '\0')
            return -1;
        if (p[1] == '-' && p[2] != ']' && p[2] != '\0') {
            to = p[2];
            p += 2;
        }
        if (to < from)
            return -1;
        for (unsigned int c = from; c <= to; c++)
            set[c / 8] |= (unsigned char)(1U << (c % 8));
    }
    if (invert) {
        for (int i = 0; i < 32; i++)
            set[i] = (unsigned char)~set[i];
    }
    *format = (const char *)p + 1;
    return 0;
}

/* One conversion, from behind the '%'. -1 if it is wrong or not supported. */
static int parse_conversion(const char **format, struct conversion *c)
{
    const char *p = *format;
    int has_width = *p >= '0' && *p <= '9';

    c->discard = 0;
    c->width = 0;
    c->length = LEN_NONE;
    if (*p == '%') {
        c->conv = '%';
        *format = p + 1;
        return 0;
    }
    if (*p == '*') {
        c->discard = 1;
        p++;
        has_width = *p >= '0' && *p <= '9';
    }
    for (; *p >= '0' && *p <= '9'; p++) {
        if (__builtin_mul_overflow(c->width, 10, &c->width) ||
            __builtin_add_overflow(c->width, *p - '0', &c->width))
            return -1;
    }
    if (has_width && c->width == 0)
        return -1;
    switch (*p) {
    case 'h': c->length = LEN_H; break;
    case 'l': c->length = LEN_L; break;
    case 'j': c->length = LEN_J; break;
    case 'z': c->length = LEN_Z; break;
    case 't': c->length = LEN_T; break;
    default: break;
    }
    if (c->length != LEN_NONE)
        p++;
    if ((c->length == LEN_H && *p == 'h') || (c->length == LEN_L && *p == 'l')) {
        c->length = c->length == LEN_H ? LEN_HH : LEN_LL;
        p++;
    }
    c->conv = *p;
    if (*p == '\0')
        return -1;
    *format = p + 1;
    switch (c->conv) {
    case 'd': case 'i': case 'o': case 'u': case 'x': case 'X':
        return 0;
    case 'n':
        return c->discard || has_width ? -1 : 0;
    case 'a': case 'e': case 'f': case 'g': case 'A': case 'E': case 'F': case 'G':
        return c->length == LEN_NONE || c->length == LEN_L ? 0 : -1;
    case 'c': case 's': case 'p':
        return c->length == LEN_NONE ? 0 : -1;
    case '[':
        return c->length == LEN_NONE ? parse_set(format, c->set) : -1;
    default:
        return -1;
    }
}

static int is_valid(const char *format)
{
    struct conversion c;

    while (*format != '\0') {
        if (*format++ == '%' && parse_conversion(&format, &c) != 0)
            return 0;
    }
    return 1;
}

static int bits_of(enum length length)
{
    switch (length) {
    case LEN_HH: return 8;
    case LEN_H: return 16;
    case LEN_NONE: return 32;
    default: return 64;
    }
}

static void store(void *to, enum length length, unsigned long value)
{
    switch (length) {
    case LEN_HH: *(unsigned char *)to = (unsigned char)value; break;
    case LEN_H: *(unsigned short *)to = (unsigned short)value; break;
    case LEN_NONE: *(unsigned int *)to = (unsigned int)value; break;
    case LEN_LL: *(unsigned long long *)to = value; break;
    default: *(unsigned long *)to = value; break;
    }
}

/* The conversions return 1, or 0 if the input does not match. to is NULL with '*'. */

static int read_integer(struct source *in, const struct conversion *c, void *to)
{
    size_t left = c->width != 0 ? (size_t)c->width : (size_t)-1;
    int base = c->conv == 'o' ? 8 : c->conv == 'i' ? 0 : 10;
    int is_signed = c->conv == 'd' || c->conv == 'i';
    int bits = c->conv == 'p' ? 64 : bits_of(c->length);
    int negative = 0;
    int digits = 0;
    int range = 0;
    unsigned long value = 0;
    unsigned long limit;
    int next = peek(in);

    if (c->conv == 'x' || c->conv == 'X' || c->conv == 'p')
        base = 16;
    if (next == '+' || next == '-') {
        negative = next == '-';
        take(in);
        left--;
    }
    if ((base == 0 || base == 16) && left > 0 && peek(in) == '0') {
        take(in);
        left--;
        digits = 1;
        if (left > 0 && ((next = peek(in)) == 'x' || next == 'X')) {
            /* "0x" alone is only the beginning of a number. */
            take(in);
            left--;
            digits = 0;
            base = 16;
        } else if (base == 0) {
            base = 8;
        }
    }
    if (base == 0)
        base = 10;
    for (; left > 0 && slop_digit_value(next = peek(in)) < base; left--) {
        take(in);
        digits = 1;
        if (__builtin_mul_overflow(value, (unsigned long)base, &value) ||
            __builtin_add_overflow(value, (unsigned long)slop_digit_value(next), &value))
            range = 1;
    }
    if (!digits)
        return 0;
    if (to == NULL)
        return 1;
    limit = ~0UL >> (64 - bits);
    if (is_signed)
        limit = (limit >> 1) + (unsigned long)negative;
    if (range || value > limit) {
        errno = ERANGE;
        return 0;
    }
    store(to, c->conv == 'p' ? LEN_L : c->length, negative ? 0 - value : value);
    return 1;
}

static int read_float(struct source *in, const struct conversion *c, void *to)
{
    struct slop_float_text t = {0};
    size_t left = c->width != 0 ? (size_t)c->width : (size_t)-1;
    double value;

    for (; left > 0 && slop_float_take(&t, peek(in)); left--)
        take(in);
    if (!slop_float_whole(&t))
        return 0;
    if (to == NULL)
        return 1;
    value = slop_float_value(&t, c->length == LEN_NONE);
    /* An infinity from digits: the number is too large, and errno is ERANGE. */
    if (t.digits != 0 && __builtin_isinf(value))
        return 0;
    if (c->length == LEN_NONE)
        *(float *)to = (float)value;
    else
        *(double *)to = value;
    return 1;
}

static int read_text(struct source *in, const struct conversion *c, char *to)
{
    size_t left = c->width != 0 ? (size_t)c->width : c->conv == 'c' ? 1 : (size_t)-1;
    size_t n = 0;
    int next;

    for (; n < left && (next = peek(in)) != EOF; n++) {
        if (c->conv == 's' && slop_is_space(next))
            break;
        if (c->conv == '[' && !(c->set[next / 8] & (1U << (next % 8))))
            break;
        take(in);
        if (to != NULL)
            to[n] = (char)next;
    }
    /* %c wants exactly its width, and writes no NUL. */
    if (c->conv == 'c')
        return n == left;
    if (n != 0 && to != NULL)
        to[n] = '\0';
    return n != 0;
}

/* A stream that has nothing left because of a read error. This does not read. */
static int is_broken(const struct source *in)
{
    return in->f != NULL && in->f->pos == in->f->len && (in->f->flags & SLOP_F_ERR);
}

/* EOF is for an end or a read error before the first conversion is complete. After that the
 * number of stored items counts, and ferror and errno tell of the error. */
static int scan(struct source *in, const char *format, va_list ap)
{
    struct conversion c;
    int stored = 0;
    int converted = 0;

    if (!is_valid(format)) {
        errno = EINVAL;
        return EOF;
    }
    while (*format != '\0') {
        unsigned char directive = (unsigned char)*format++;
        int ok;

        if (slop_is_space(directive)) {
            skip_spaces(in);
            continue;
        }
        if (directive == '%') {
            (void)parse_conversion(&format, &c); /* checked above */
            if (c.conv == 'n') {
                if (in->taken > ~0UL >> (65 - bits_of(c.length))) {
                    errno = ERANGE;
                    return stored;
                }
                store(va_arg(ap, void *), c.length, in->taken);
                converted = 1;
                continue;
            }
            if (c.conv != 'c' && c.conv != '[')
                skip_spaces(in);
        }
        int next = peek(in);
        if (next == EOF)
            return converted ? stored : EOF;
        if (directive != '%' || c.conv == '%') {
            if (next != directive)
                return stored;
            take(in);
            continue;
        }
        void *to = c.discard ? NULL : va_arg(ap, void *);

        switch (c.conv) {
        case 'c': case 's': case '[':
            ok = read_text(in, &c, to);
            break;
        case 'a': case 'e': case 'f': case 'g': case 'A': case 'E': case 'F': case 'G':
            ok = read_float(in, &c, to);
            break;
        default:
            ok = read_integer(in, &c, to);
            break;
        }
        if (!ok)
            return converted || !is_broken(in) ? stored : EOF;
        converted = 1;
        stored += !c.discard;
    }
    return stored;
}

int vsscanf(const char *text, const char *format, va_list ap)
{
    struct source in = {NULL, (const unsigned char *)text, 0};

    return scan(&in, format, ap);
}

int vfscanf(FILE *stream, const char *format, va_list ap)
{
    struct source in = {stream, NULL, 0};

    slop_stream_lock(stream);
    int ret = scan(&in, format, ap);
    slop_mutex_unlock(&stream->lock);
    return ret;
}

int vscanf(const char *format, va_list ap)
{
    return vfscanf(stdin, format, ap);
}

int sscanf(const char *text, const char *format, ...)
{
    va_list ap;

    va_start(ap, format);
    int ret = vsscanf(text, format, ap);
    va_end(ap);
    return ret;
}

int fscanf(FILE *stream, const char *format, ...)
{
    va_list ap;

    va_start(ap, format);
    int ret = vfscanf(stream, format, ap);
    va_end(ap);
    return ret;
}

int scanf(const char *format, ...)
{
    va_list ap;

    va_start(ap, format);
    int ret = vfscanf(stdin, format, ap);
    va_end(ap);
    return ret;
}
