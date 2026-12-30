/* Arrays of wchar_t (C17 7.29.4). Elements compare as wchar_t, which is signed. */

#include <stddef.h>
#include <string.h>
#include <wchar.h>

wchar_t *wmemcpy(wchar_t *dest, const wchar_t *src, size_t count)
{
    return memcpy(dest, src, count * sizeof *src);
}

wchar_t *wmemmove(wchar_t *dest, const wchar_t *src, size_t count)
{
    return memmove(dest, src, count * sizeof *src);
}

wchar_t *wmemset(wchar_t *dest, wchar_t value, size_t count)
{
    for (size_t i = 0; i < count; i++)
        dest[i] = value;
    return dest;
}

int wmemcmp(const wchar_t *left, const wchar_t *right, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        if (left[i] != right[i])
            return left[i] < right[i] ? -1 : 1;
    }
    return 0;
}

wchar_t *wmemchr(const wchar_t *s, wchar_t c, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        if (s[i] == c)
            return (wchar_t *)(s + i);
    }
    return NULL;
}

size_t wcslen(const wchar_t *s)
{
    size_t n = 0;

    while (s[n] != 0)
        n++;
    return n;
}

wchar_t *wcscpy(wchar_t *dest, const wchar_t *src)
{
    return wmemcpy(dest, src, wcslen(src) + 1);
}

/* As strncpy: fills up with zeros, and writes no zero if src is too long. */
wchar_t *wcsncpy(wchar_t *dest, const wchar_t *src, size_t count)
{
    size_t i = 0;

    for (; i < count && src[i] != 0; i++)
        dest[i] = src[i];
    for (; i < count; i++)
        dest[i] = 0;
    return dest;
}

wchar_t *wcscat(wchar_t *dest, const wchar_t *src)
{
    (void)wcscpy(dest + wcslen(dest), src);
    return dest;
}

int wcsncmp(const wchar_t *left, const wchar_t *right, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        if (left[i] != right[i])
            return left[i] < right[i] ? -1 : 1;
        if (left[i] == 0)
            break;
    }
    return 0;
}

int wcscmp(const wchar_t *left, const wchar_t *right)
{
    return wcsncmp(left, right, (size_t)-1);
}

wchar_t *wcschr(const wchar_t *s, wchar_t c)
{
    return wmemchr(s, c, wcslen(s) + 1);
}

wchar_t *wcsrchr(const wchar_t *s, wchar_t c)
{
    for (size_t i = wcslen(s) + 1; i-- > 0;) {
        if (s[i] == c)
            return (wchar_t *)(s + i);
    }
    return NULL;
}

wchar_t *wcsstr(const wchar_t *haystack, const wchar_t *needle)
{
    size_t n = wcslen(needle);

    for (size_t left = wcslen(haystack); left >= n; left--, haystack++) {
        if (wmemcmp(haystack, needle, n) == 0)
            return (wchar_t *)haystack;
        if (left == 0)
            break;
    }
    return NULL;
}
