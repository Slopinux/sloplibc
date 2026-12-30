/* getdelim and getline (POSIX). */

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "stdio-impl.h"

#define FIRST_SIZE 128

/* Makes room for need bytes; at least doubles, so a long line is not copied often. */
static int grow(char **line, size_t *size, size_t need)
{
    size_t bytes = *size < FIRST_SIZE / 2 ? FIRST_SIZE : *size;
    char *larger;

    if (need > (size_t)SSIZE_MAX) {
        errno = EOVERFLOW;
        return -1;
    }
    while (bytes < need)
        bytes *= 2;
    larger = realloc(*line, bytes);
    if (larger == NULL)
        return -1;
    *line = larger;
    *size = bytes;
    return 0;
}

ssize_t getdelim(char **line, size_t *size, int delimiter, FILE *stream)
{
    size_t used = 0;
    ssize_t ret = -1;

    slop_stream_lock(stream);
    if (line == NULL || size == NULL) {
        errno = EINVAL;
        stream->flags |= SLOP_F_ERR;
        slop_mutex_unlock(&stream->lock);
        return -1;
    }
    if (*line == NULL)
        *size = 0;
    for (;;) {
        if (!slop_stdio_fill(stream)) {
            if (used != 0 && !(stream->flags & SLOP_F_ERR))
                ret = (ssize_t)used;
            break;
        }
        const unsigned char *from = stream->buf + stream->pos;
        size_t take = stream->len - stream->pos;
        const unsigned char *end = memchr(from, delimiter, take);

        if (end != NULL)
            take = (size_t)(end - from) + 1;
        if (take >= *size - used && grow(line, size, used + take + 1) != 0) {
            stream->flags |= SLOP_F_ERR; /* POSIX: also for an error without input */
            break;
        }
        memcpy(*line + used, from, take);
        used += take;
        stream->pos += take;
        if (end != NULL) {
            ret = (ssize_t)used;
            break;
        }
    }
    slop_mutex_unlock(&stream->lock);
    if (ret >= 0)
        (*line)[used] = '\0';
    return ret;
}

ssize_t getline(char **line, size_t *size, FILE *stream)
{
    return getdelim(line, size, '\n', stream);
}
