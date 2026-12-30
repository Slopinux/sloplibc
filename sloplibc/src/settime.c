/* clock_settime (POSIX, clock_settime(2)). */

#include <errno.h>
#include <time.h>

#include "slop_syscall.h"

int clock_settime(clockid_t clock_id, const struct timespec *tp)
{
    long ret = slop_syscall2(SLOP_SYS_clock_settime, (long)clock_id, (long)tp);

    if (slop_syscall_failed(ret)) {
        errno = (int)-ret;
        return -1;
    }
    return 0;
}
