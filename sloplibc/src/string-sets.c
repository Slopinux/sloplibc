/*
 * String functions that few programs of Slopinux use (C17 7.24, POSIX), apart from string.c, which
 * every program links. As there, none can fail but strndup, and bytes are unsigned char.
 */

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

size_t strnlen(const char *s, size_t count)
{
    size_t n = 0;

    while (n < count && s[n] != '\0')
        n++;
    return n;
}

/* Appends at most count bytes and always a NUL: dest needs one byte more than that. */
char *strncat(char *dest, const char *src, size_t count)
{
    char *end = dest + strlen(dest);
    size_t n = strnlen(src, count);

    memcpy(end, src, n);
    end[n] = '\0';
    return dest;
}

/* Bytes at the start of s that are (in = 1) or are not (in = 0) in set. */
static size_t span(const char *s, const char *set, int in)
{
    size_t n = 0;

    while (s[n] != '\0' && (strchr(set, s[n]) != NULL) == in)
        n++;
    return n;
}

size_t strspn(const char *s, const char *set)
{
    return span(s, set, 1);
}

size_t strcspn(const char *s, const char *set)
{
    return span(s, set, 0);
}

char *strpbrk(const char *s, const char *set)
{
    s += span(s, set, 0);
    return *s != '\0' ? (char *)s : NULL;
}

char *strndup(const char *s, size_t count)
{
    size_t n = strnlen(s, count);
    char *copy = malloc(n + 1);

    if (copy == NULL)
        return NULL;
    memcpy(copy, s, n);
    copy[n] = '\0';
    return copy;
}
