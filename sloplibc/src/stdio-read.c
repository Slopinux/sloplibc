/* Looking at the next byte of a stream, and ungetc (C17 7.21.7.10). */

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "stdio-impl.h"

int slop_stdio_fill(FILE *f)
{
    if (slop_stdio_prepare_read(f) != 0)
        return 0;
    if (f->pos != f->len)
        return 1;
    if (f->flags & (SLOP_F_EOF | SLOP_F_ERR))
        return 0;
    /* The caller may only look at the byte, so keep room before it for ungetc. An
     * unbuffered stream reads one byte into its own array. */
    return slop_stdio_refill(f, 1, f->cap == 0 ? 1 : f->cap - 1) > 0;
}

int ungetc(int c, FILE *stream)
{
    int ret = EOF;

    if (c == EOF)
        return EOF;
    slop_stream_lock(stream);
    if (slop_stdio_prepare_read(stream) == 0) {
        size_t room = stream->cap == 0 ? BUFSIZ : stream->cap;

        if (stream->pos == 0 && stream->len < room) {
            memmove(stream->buf + 1, stream->buf, stream->len);
            stream->pos++;
            stream->len++;
        }
        if (stream->pos != 0) {
            stream->buf[--stream->pos] = (unsigned char)c;
            stream->flags &= ~SLOP_F_EOF;
            ret = (unsigned char)c;
        }
    }
    slop_mutex_unlock(&stream->lock);
    return ret;
}
