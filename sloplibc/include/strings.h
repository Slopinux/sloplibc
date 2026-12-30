#ifndef SLOP_STRINGS_H
#define SLOP_STRINGS_H

#include <stddef.h>

/* POSIX <strings.h>. Upper and lower case are those of ASCII, as in ctype.h. */
int strcasecmp(const char *left, const char *right);
int strncasecmp(const char *left, const char *right, size_t count);
/* The position of the lowest bit that is set, from 1; 0 for 0. */
int ffs(int value);

/* Also in string.h; both are older than memcmp and memset, which new programs use. */
int bcmp(const void *left, const void *right, size_t count);
void bzero(void *s, size_t count);

#endif
