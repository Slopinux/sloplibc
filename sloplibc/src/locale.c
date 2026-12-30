/* The "C" locale (C17 7.11). */

#include <limits.h>
#include <locale.h>
#include <stddef.h>
#include <string.h>

char *setlocale(int category, const char *name)
{
    if (category < LC_CTYPE || category > LC_ALL)
        return NULL;
    if (name != NULL && *name != '\0' && strcmp(name, "C") != 0 && strcmp(name, "POSIX") != 0)
        return NULL;
    return (char *)"C";
}

struct lconv *localeconv(void)
{
    static char none[] = "";
    static char point[] = ".";
    /* C17 7.11.2.1: CHAR_MAX means that the value is not available. */
    static struct lconv c = {
        point, none, none, none, none, none, none, none, none,
        CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX,
        none, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX,
    };

    return &c;
}
