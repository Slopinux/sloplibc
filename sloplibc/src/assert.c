/* A failed assert. It does not use stdio, whose locks this thread may hold. */

#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/uio.h>

void slop_assert_failed(const char *condition, const char *file, int line, const char *function)
{
    char digits[12];
    char *number = digits + sizeof digits - 1;
    struct iovec parts[8];
    int n = 0;

    *number = '\0';
    do {
        *--number = (char)('0' + line % 10);
        line /= 10;
    } while (line > 0);

    const char *const texts[] = {file, ":", number, ": ", function, ": assertion failed: ",
                                 condition, "\n"};
    for (; n < 8; n++)
        parts[n] = (struct iovec){(void *)texts[n], strlen(texts[n])};
    (void)writev(2, parts, n);
    abort();
}
