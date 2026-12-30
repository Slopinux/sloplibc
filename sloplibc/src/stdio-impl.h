#ifndef SLOP_STDIO_IMPL_H
#define SLOP_STDIO_IMPL_H

#include <stddef.h>
#include <stdio.h>
#include "mutex.h"

/* Stream flags. */
#define SLOP_F_READ    0x01u /* opened for reading */
#define SLOP_F_WRITE   0x02u /* opened for writing */
#define SLOP_F_EOF     0x04u /* end-of-file indicator */
#define SLOP_F_ERR     0x08u /* error indicator */
#define SLOP_F_LINEBUF 0x10u /* flush after a newline */
#define SLOP_F_STATIC  0x20u /* stdin/stdout/stderr: not freed by fclose */
#define SLOP_F_SOUGHT  0x40u /* fseek has set the position */

/* What the buffer currently holds. */
enum slop_file_state {
    SLOP_IDLE = 0,
    SLOP_READING, /* buf[pos..len) is unread input */
    SLOP_WRITING  /* buf[0..pos) is pending output */
};

struct slop_file {
    int fd;
    unsigned int flags;
    _Atomic enum slop_file_state state; /* flush-all can skip a blocked reader */
    unsigned char *buf; /* the array in use; cap 0: unbuffered */
    unsigned char *own; /* the stream's BUFSIZ bytes, NULL for stderr */
    size_t cap;
    size_t pos;
    size_t len;
    struct slop_file *next; /* list of open streams, for fflush(NULL) and exit */
    struct slop_mutex lock;
};

void slop_stream_lock(FILE *stream);

/* Caller holds the stream lock for the entire operation, including all
 * fragments of a formatted conversion. Returns the bytes accepted. */
size_t slop_stdio_write(FILE *f, const void *data, size_t n);

/* The parts of stdio.c and fopen.c that the other files with stdio functions need. Again the
 * caller holds the lock. */
int slop_stdio_prepare_read(FILE *f); /* 0, or -1: not for reading, or a failed flush */
int slop_stdio_flush_output(FILE *f); /* 0 or EOF */
/* Reads once, up to room bytes to buf + at. The byte count, 0 at end of file, -1. */
long slop_stdio_refill(FILE *f, size_t at, size_t room);

/* 1 if buf[pos] is the next byte of input, after reading more if needed. 0 at the end of
 * the file or after an error; the indicators say which. */
int slop_stdio_fill(FILE *f);

/* fopen's mode string as flags of open(2); -1 if it is not valid. */
int slop_stdio_mode(const char *mode, int *oflags);
/* A stream with its buffer that is not open yet; NULL without memory. */
FILE *slop_stdio_new(void);
void slop_stdio_start(FILE *f, int fd, int oflags);

#endif
