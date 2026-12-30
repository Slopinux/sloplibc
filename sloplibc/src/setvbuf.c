/* setvbuf and setbuf (C17 7.21.5.5, 7.21.5.6). */

#include <errno.h>
#include <stddef.h>
#include <stdio.h>

#include "stdio-impl.h"

/* stderr has no array of its own; only a program that asks for one gets it. */
static unsigned char stderr_buf[BUFSIZ];

int setvbuf(FILE *stream, char *buf, int mode, size_t size)
{
    int ret = -1;

    slop_stream_lock(stream);
    size_t waiting = stream->state == SLOP_WRITING ? stream->pos : stream->len - stream->pos;

    if (waiting != 0 || (mode != _IOFBF && mode != _IOLBF && mode != _IONBF)) {
        errno = EINVAL;
    } else {
        stream->flags &= ~SLOP_F_LINEBUF;
        if (mode == _IOLBF)
            stream->flags |= SLOP_F_LINEBUF;
        /* ungetc needs one byte beside the one that is read, so an array of one is not
         * used. An unbuffered stream keeps its own array for ungetc. */
        if (mode != _IONBF && buf != NULL && size > 1) {
            stream->buf = (unsigned char *)buf;
            stream->cap = size;
        } else {
            stream->buf = stream->own != NULL ? stream->own : stderr_buf;
            stream->cap = mode == _IONBF ? 0 : BUFSIZ;
        }
        stream->pos = 0;
        stream->len = 0;
        ret = 0;
    }
    slop_mutex_unlock(&stream->lock);
    return ret;
}

void setbuf(FILE *stream, char *buf)
{
    (void)setvbuf(stream, buf, buf != NULL ? _IOFBF : _IONBF, BUFSIZ);
}
