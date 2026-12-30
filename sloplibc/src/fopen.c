/* fopen (C17 7.21.5.3), with its mode string and the memory of a stream. */

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "stdio-impl.h"

int slop_stdio_mode(const char *mode, int *oflags)
{
    int plus = 0;
    int binary = 0;
    int excl = 0;
    int flags;
    const char *m;

    switch (mode[0]) {
    case 'r':
        flags = O_RDONLY;
        break;
    case 'w':
        flags = O_WRONLY | O_CREAT | O_TRUNC;
        break;
    case 'a':
        flags = O_WRONLY | O_CREAT | O_APPEND;
        break;
    default:
        return -1;
    }

    for (m = mode + 1; *m != '\0'; m++) {
        if (*m == '+' && !plus)
            plus = 1;
        else if (*m == 'b' && !binary)
            binary = 1;
        else if (*m == 'x' && !excl && mode[0] == 'w')
            excl = 1;
        else
            return -1;
    }

    if (plus)
        flags = (flags & ~O_ACCMODE) | O_RDWR;
    if (excl)
        flags |= O_EXCL;
    *oflags = flags | O_CLOEXEC;
    return 0;
}

FILE *slop_stdio_new(void)
{
    /* The buffer is right after the structure. */
    return malloc(sizeof(struct slop_file) + BUFSIZ);
}

FILE *fopen(const char *path, const char *mode)
{
    struct slop_file *f;
    int oflags;
    int fd;

    if (slop_stdio_mode(mode, &oflags) != 0) {
        errno = EINVAL;
        return NULL;
    }

    /* Allocate before opening so a failed allocation leaves nothing to undo. */
    f = slop_stdio_new();
    if (f == NULL)
        return NULL;

    fd = open(path, oflags, 0666);
    if (fd < 0) {
        free(f);
        return NULL;
    }
    slop_stdio_start(f, fd, oflags);
    return f;
}
