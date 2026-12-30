/* fgets (C17 7.21.7.2). */

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "stdio-impl.h"

char *fgets(char *s, int n, FILE *stream)
{
    size_t room = n > 0 ? (size_t)n - 1 : 0;
    size_t used = 0;
    int ok = n > 0;

    slop_stream_lock(stream);
    while (used < room) {
        if (!slop_stdio_fill(stream)) {
            /* The rest of a file without a newline is a line; what an error cut off is not. */
            ok = used != 0 && !(stream->flags & SLOP_F_ERR);
            break;
        }
        const unsigned char *from = stream->buf + stream->pos;
        size_t take = stream->len - stream->pos;

        if (take > room - used)
            take = room - used;
        const unsigned char *end = memchr(from, '\n', take);
        if (end != NULL)
            take = (size_t)(end - from) + 1;
        memcpy(s + used, from, take);
        used += take;
        stream->pos += take;
        if (end != NULL)
            break;
    }
    slop_mutex_unlock(&stream->lock);
    if (!ok)
        return NULL;
    s[used] = '\0';
    return s;
}
