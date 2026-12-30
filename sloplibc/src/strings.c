/* <strings.h> (POSIX), for ASCII only. */

#include <string.h>
#include <strings.h>

static int lower(unsigned char c)
{
    return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c;
}

int strncasecmp(const char *left, const char *right, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        int a = lower((unsigned char)left[i]);
        int b = lower((unsigned char)right[i]);

        if (a != b || a == '\0')
            return a - b;
    }
    return 0;
}

int strcasecmp(const char *left, const char *right)
{
    return strncasecmp(left, right, (size_t)-1);
}

int ffs(int value)
{
    return value == 0 ? 0 : __builtin_ctz((unsigned int)value) + 1;
}

void bzero(void *s, size_t count)
{
    memset(s, 0, count);
}
