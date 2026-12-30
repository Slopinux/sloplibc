#ifndef SLOP_WCHAR_H
#define SLOP_WCHAR_H

#include <stddef.h>

/*
 * Arrays of wchar_t (C17 7.29.4). There is no conversion from or to bytes and no input or
 * output, because only the "C" locale exists (D-014): mbrtowc, wprintf, fgetwc and the like
 * are missing, and so are their types.
 */
#ifndef WCHAR_MAX
#define WCHAR_MIN (-2147483647 - 1)
#define WCHAR_MAX 2147483647
#endif
typedef unsigned int wint_t;
#define WEOF 0xffffffffU

wchar_t *wmemcpy(wchar_t *dest, const wchar_t *src, size_t count);
wchar_t *wmemmove(wchar_t *dest, const wchar_t *src, size_t count);
wchar_t *wmemset(wchar_t *dest, wchar_t value, size_t count);
int wmemcmp(const wchar_t *left, const wchar_t *right, size_t count);
wchar_t *wmemchr(const wchar_t *s, wchar_t c, size_t count);
size_t wcslen(const wchar_t *s);
wchar_t *wcscpy(wchar_t *dest, const wchar_t *src);
wchar_t *wcsncpy(wchar_t *dest, const wchar_t *src, size_t count);
wchar_t *wcscat(wchar_t *dest, const wchar_t *src);
int wcscmp(const wchar_t *left, const wchar_t *right);
int wcsncmp(const wchar_t *left, const wchar_t *right, size_t count);
wchar_t *wcschr(const wchar_t *s, wchar_t c);
wchar_t *wcsrchr(const wchar_t *s, wchar_t c);
wchar_t *wcsstr(const wchar_t *haystack, const wchar_t *needle);

#endif
