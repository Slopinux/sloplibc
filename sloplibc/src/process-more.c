/* Process functions that no program of Slopinux needs, apart from process.c. */

#include <errno.h>
#include <sys/wait.h>
#include <unistd.h>

#include "mutex.h"
#include "slop_syscall.h"

pid_t wait(int *status)
{
    return waitpid(-1, status, 0);
}

int dup(int fd)
{
    long ret = slop_syscall1(SLOP_SYS_dup, (long)fd);

    if (slop_syscall_failed(ret)) {
        errno = (int)-ret;
        return -1;
    }
    return (int)ret;
}

pid_t getppid(void)
{
    return (pid_t)slop_syscall0(SLOP_SYS_getppid); /* cannot fail */
}

/* The environment may not change while the kernel copies it, as in execvp. */
int execv(const char *path, char *const argv[])
{
    slop_mutex_lock(&slop_env_mutex);
    int ret = execve(path, argv, environ);
    int error = errno;
    slop_mutex_unlock(&slop_env_mutex);
    errno = error;
    return ret;
}
