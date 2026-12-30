/* fdopen (POSIX). */

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "stdio-impl.h"

FILE *fdopen(int fd, const char *mode)
{
    int want;
    int have;

    if (slop_stdio_mode(mode, &want) != 0) {
        errno = EINVAL;
        return NULL;
    }
    have = fcntl(fd, F_GETFL);
    if (have < 0)
        return NULL;
    if ((have & O_ACCMODE) != O_RDWR && (have & O_ACCMODE) != (want & O_ACCMODE)) {
        errno = EINVAL;
        return NULL;
    }
    FILE *f = slop_stdio_new();
    if (f == NULL)
        return NULL;
    if ((want & O_APPEND) && !(have & O_APPEND) &&
        fcntl(fd, F_SETFL, have | O_APPEND) != 0) {
        free(f);
        return NULL;
    }
    slop_stdio_start(f, fd, want);
    return f;
}
