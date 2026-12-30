/* perror (C17 7.21.10.4). */

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "stdio-impl.h"

void perror(const char *text)
{
    const char *error = strerror(errno);

    slop_stream_lock(stderr);
    if (text != NULL && *text != '\0') {
        (void)slop_stdio_write(stderr, text, strlen(text));
        (void)slop_stdio_write(stderr, ": ", 2);
    }
    (void)slop_stdio_write(stderr, error, strlen(error));
    (void)slop_stdio_write(stderr, "\n", 1);
    slop_mutex_unlock(&stderr->lock);
}
