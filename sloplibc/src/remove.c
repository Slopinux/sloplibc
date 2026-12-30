/* remove (C17 7.21.4.1, POSIX). */

#include <errno.h>
#include <stdio.h>
#include <unistd.h>

int remove(const char *path)
{
    if (unlink(path) == 0)
        return 0;
    /* Linux's answer for a directory; POSIX then asks for rmdir. */
    return errno == EISDIR ? rmdir(path) : -1;
}
