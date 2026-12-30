/* asctime and ctime (C17 7.27.3.1, 7.27.3.2) and the _r variants of POSIX. */

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <time.h>

/* "Sun Sep 16 01:03:52 1973\n" and a NUL: the size that POSIX gives the array of asctime_r. */
#define TEXT_SIZE 26

char *asctime_r(const struct tm *tm, char *text)
{
    static const char days[7][4] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    static const char months[12][4] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                       "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    int n = snprintf(text, TEXT_SIZE, "%s %s%3d %.2d:%.2d:%.2d %ld\n",
                     tm->tm_wday >= 0 && tm->tm_wday < 7 ? days[tm->tm_wday] : "???",
                     tm->tm_mon >= 0 && tm->tm_mon < 12 ? months[tm->tm_mon] : "???",
                     tm->tm_mday, tm->tm_hour, tm->tm_min, tm->tm_sec, 1900L + tm->tm_year);

    /* The standard leaves this undefined: the array would overflow. */
    if (n >= TEXT_SIZE) {
        errno = EOVERFLOW;
        return NULL;
    }
    return text;
}

char *asctime(const struct tm *tm)
{
    static _Thread_local char text[TEXT_SIZE];

    return asctime_r(tm, text);
}

char *ctime_r(const time_t *timer, char *text)
{
    struct tm tm;

    return localtime_r(timer, &tm) != NULL ? asctime_r(&tm, text) : NULL;
}

char *ctime(const time_t *timer)
{
    struct tm tm;

    return localtime_r(timer, &tm) != NULL ? asctime(&tm) : NULL;
}
