#ifndef SLOP_STDIO_H
#define SLOP_STDIO_H

#include <stdarg.h>
#include <stddef.h>
#include <sys/types.h>

/*
 * Slopinux standard I/O (D-015, D-162). Each operation locks its stream.
 * Finish all direct uses before fclose. After a multithreaded fork, busy
 * streams in the child lose their buffers and report an error. Any held
 * stream lock counts as busy, even during a read-only query like ferror.
 * Streams are fully buffered except
 * stdout (line buffered) and stderr (unbuffered); reading stdin flushes stdout first.
 * Buffered output is flushed when main returns, not by _exit. Every stream opened by
 * fopen has O_CLOEXEC set.
 */

typedef struct slop_file FILE;

#define EOF (-1)
#define BUFSIZ 4096

/* Origins of fseek; also in unistd.h. */
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

/* Modes of setvbuf. */
#define _IOFBF 0
#define _IOLBF 1
#define _IONBF 2

extern FILE *stdin;
extern FILE *stdout;
extern FILE *stderr;

/*
 * mode: "r", "w" or "a", optionally followed by '+', 'b' (ignored) and, with "w",
 * 'x' (fail with EEXIST if the file exists), each at most once and in any order.
 * Other modes fail with EINVAL. New files are created with mode 0666 minus the umask.
 */
FILE *fopen(const char *path, const char *mode);
/* A stream for an open descriptor, which then belongs to it. The mode must fit how the
 * descriptor was opened (EINVAL); "w" does not empty the file, "a" sets O_APPEND, and
 * FD_CLOEXEC stays as it is. */
FILE *fdopen(int fd, const char *mode);
int fileno(FILE *stream);
int fclose(FILE *stream);
int fflush(FILE *stream);

/*
 * Before any other use of the stream. The array must stay until fclose, or for stdout
 * and stderr until the program ends. Without one the stream takes its own BUFSIZ bytes,
 * whatever size says. 0, or -1 with errno EINVAL: unknown mode, or data is in the buffer.
 */
int setvbuf(FILE *stream, char *buf, int mode, size_t size);
void setbuf(FILE *stream, char *buf);

size_t fread(void *ptr, size_t size, size_t nmemb, FILE *stream);
size_t fwrite(const void *ptr, size_t size, size_t nmemb, FILE *stream);

int fgetc(FILE *stream);
int getc(FILE *stream);
int getchar(void);
/* One byte can always be pushed back after a read. More fit as long as the buffer has room;
 * then the result is EOF. */
int ungetc(int c, FILE *stream);
/* A line with its newline, at most n - 1 bytes. NULL at the end of the file or after an
 * error. */
char *fgets(char *s, int n, FILE *stream);
/* Reads a line of any length into *line, which malloc made or which is NULL, and enlarges it.
 * Returns the length, or -1 at the end of the file or after an error. The caller frees
 * *line, also after -1. */
ssize_t getline(char **line, size_t *size, FILE *stream);
ssize_t getdelim(char **line, size_t *size, int delimiter, FILE *stream);
int fputc(int c, FILE *stream);
int putc(int c, FILE *stream);
int putchar(int c);
int fputs(const char *s, FILE *stream);
int puts(const char *s);

int feof(FILE *stream);
int ferror(FILE *stream);
void clearerr(FILE *stream);

/* Position in the file. Pending output is written first. A successful fseek forgets what
 * ungetc pushed back and clears the end-of-file indicator. A stream that
 * only appends starts at the end of the file. */
typedef struct {
    off_t slop_position;
} fpos_t;
int fseek(FILE *stream, long offset, int whence);
int fseeko(FILE *stream, off_t offset, int whence);
long ftell(FILE *stream);
off_t ftello(FILE *stream);
void rewind(FILE *stream);
int fgetpos(FILE *stream, fpos_t *position);
int fsetpos(FILE *stream, const fpos_t *position);

/* Deletes a file or an empty directory. */
int remove(const char *path);
/* Writes "text: " (unless text is NULL or empty) and the text of errno to stderr. */
void perror(const char *text);

/*
 * Formatted output (D-015). Supported: flags "-+ #0", width and precision (digits or
 * '*'), lengths hh h l ll j z t, conversions d i u o x X c s p %, and f F e E g G a A
 * for double (exact, rounded half to even). %n, wide characters (%lc %ls) and L fail
 * with EINVAL before anything is written. A result longer than INT_MAX fails with
 * EOVERFLOW, also before the conversion that would pass it is written. %s of NULL
 * prints "(null)"; %p prints "0x" and lowercase hex ("0x0" for NULL).
 */
int printf(const char *format, ...) __attribute__((format(printf, 1, 2)));
int fprintf(FILE *stream, const char *format, ...) __attribute__((format(printf, 2, 3)));
int sprintf(char *buf, const char *format, ...) __attribute__((format(printf, 2, 3)));
int snprintf(char *buf, size_t size, const char *format, ...)
    __attribute__((format(printf, 3, 4)));
int vprintf(const char *format, va_list ap) __attribute__((format(printf, 1, 0)));
int vfprintf(FILE *stream, const char *format, va_list ap)
    __attribute__((format(printf, 2, 0)));
int vsprintf(char *buf, const char *format, va_list ap)
    __attribute__((format(printf, 2, 0)));
int vsnprintf(char *buf, size_t size, const char *format, va_list ap)
    __attribute__((format(printf, 3, 0)));

/*
 * Formatted input (C17 7.21.6.2, sloplibc-004). Supported: '*', a width, lengths hh h l
 * ll j z t, conversions d i o u x X p n c s [ and %, and a e f g (also upper case) for
 * float and, with l, double. Everything else, such as L, wide characters, m and N$, fails
 * with EINVAL before anything is read; the result is then EOF. A number that does not fit its
 * type is not stored, also with %n: the call ends as if the text did not match, with errno ERANGE.
 * Always give %s and %[ a width: without one the input decides how much is written.
 */
int scanf(const char *format, ...) __attribute__((format(scanf, 1, 2)));
int fscanf(FILE *stream, const char *format, ...) __attribute__((format(scanf, 2, 3)));
int sscanf(const char *text, const char *format, ...) __attribute__((format(scanf, 2, 3)));
int vscanf(const char *format, va_list ap) __attribute__((format(scanf, 1, 0)));
int vfscanf(FILE *stream, const char *format, va_list ap)
    __attribute__((format(scanf, 2, 0)));
int vsscanf(const char *text, const char *format, va_list ap)
    __attribute__((format(scanf, 2, 0)));

#endif
