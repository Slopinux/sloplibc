/* Positions in a stream: fseek, ftell, rewind, fgetpos and fsetpos (C17 7.21.9, POSIX). */

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdio.h>
#include <unistd.h>

#include "stdio-impl.h"

/* The position of the descriptor. A stream that only appends starts at the end of the file,
 * where the kernel moves it only with the first write. */
static off_t descriptor_position(FILE *f)
{
    off_t at = lseek(f->fd, 0, SEEK_CUR);

    if (at == 0 && !(f->flags & (SLOP_F_READ | SLOP_F_SOUGHT))) {
        int flags = fcntl(f->fd, F_GETFL);

        if (flags >= 0 && (flags & O_APPEND))
            at = lseek(f->fd, 0, SEEK_END);
    }
    return at;
}

static int seek_locked(FILE *f, off_t offset, int whence)
{
    if (whence != SEEK_SET && whence != SEEK_CUR && whence != SEEK_END) {
        errno = EINVAL;
        return -1;
    }
    if (f->state == SLOP_WRITING && slop_stdio_flush_output(f) != 0)
        return -1;
    /* The file is ahead of the reader by the bytes that are still in the buffer. */
    if (f->state == SLOP_READING && whence == SEEK_CUR &&
        __builtin_sub_overflow(offset, (off_t)(f->len - f->pos), &offset)) {
        errno = EOVERFLOW;
        return -1;
    }
    if (whence == SEEK_CUR && descriptor_position(f) < 0)
        return -1;
    if (lseek(f->fd, offset, whence) < 0)
        return -1;
    f->pos = 0;
    f->len = 0;
    f->state = SLOP_IDLE;
    f->flags = (f->flags & ~SLOP_F_EOF) | SLOP_F_SOUGHT;
    return 0;
}

int fseeko(FILE *stream, off_t offset, int whence)
{
    slop_stream_lock(stream);
    int ret = seek_locked(stream, offset, whence);
    slop_mutex_unlock(&stream->lock);
    return ret;
}

int fseek(FILE *stream, long offset, int whence)
{
    return fseeko(stream, offset, whence);
}

void rewind(FILE *stream)
{
    slop_stream_lock(stream);
    (void)seek_locked(stream, 0, SEEK_SET);
    stream->flags &= ~SLOP_F_ERR;
    slop_mutex_unlock(&stream->lock);
}

static off_t tell_locked(FILE *f)
{
    off_t at;

    if (f->state == SLOP_WRITING && slop_stdio_flush_output(f) != 0)
        return -1;
    at = descriptor_position(f);
    if (at < 0 || f->state != SLOP_READING)
        return at;
    /* ungetc at the start of the file would lead before it. */
    off_t unread = (off_t)(f->len - f->pos);
    return at > unread ? at - unread : 0;
}

off_t ftello(FILE *stream)
{
    slop_stream_lock(stream);
    off_t ret = tell_locked(stream);
    slop_mutex_unlock(&stream->lock);
    return ret;
}

long ftell(FILE *stream)
{
    return ftello(stream);
}

int fgetpos(FILE *stream, fpos_t *position)
{
    off_t at = ftello(stream);

    if (at < 0)
        return -1;
    position->slop_position = at;
    return 0;
}

int fsetpos(FILE *stream, const fpos_t *position)
{
    return fseeko(stream, position->slop_position, SEEK_SET);
}
