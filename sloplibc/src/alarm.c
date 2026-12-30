/* Timers that send a signal: alarm, getitimer and setitimer, and pause to wait for one. */

#include <errno.h>
#include <sys/time.h>
#include <unistd.h>

#include "slop_syscall.h"

static int result(long ret)
{
    if (slop_syscall_failed(ret)) {
        errno = (int)-ret;
        return -1;
    }
    return (int)ret;
}

unsigned int alarm(unsigned int seconds)
{
    return (unsigned int)slop_syscall1(SLOP_SYS_alarm, (long)seconds); /* cannot fail */
}

int getitimer(int which, struct itimerval *value)
{
    return result(slop_syscall2(SLOP_SYS_getitimer, (long)which, (long)value));
}

int setitimer(int which, const struct itimerval *value, struct itimerval *old)
{
    return result(slop_syscall3(SLOP_SYS_setitimer, (long)which, (long)value, (long)old));
}

int pause(void)
{
    return result(slop_syscall0(SLOP_SYS_pause));
}
