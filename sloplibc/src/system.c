/* system (C17 7.22.4.8, POSIX), sloplibc-006. */

#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#include "mutex.h"

#ifndef SLOP_SHELL /* the test has its own */
#define SLOP_SHELL "/bin/slopsh"
#endif

/* While a command runs, the keyboard's signals are for it and not for the caller. Several
 * threads can be in system: the first one saves the actions, the last one restores them. */
static int running;
static struct sigaction old_interrupt;
static struct sigaction old_quit;

static void ignore_signals(void)
{
    const struct sigaction ignore = {.sa_handler = SIG_IGN};

    /* Fork takes this lock too, so a new process never finds it locked. */
    slop_mutex_lock(&slop_env_mutex);
    if (running++ == 0) {
        (void)sigaction(SIGINT, &ignore, &old_interrupt);
        (void)sigaction(SIGQUIT, &ignore, &old_quit);
    }
    slop_mutex_unlock(&slop_env_mutex);
}

static void restore_signals(void)
{
    slop_mutex_lock(&slop_env_mutex);
    if (--running == 0) {
        (void)sigaction(SIGINT, &old_interrupt, NULL);
        (void)sigaction(SIGQUIT, &old_quit, NULL);
    }
    slop_mutex_unlock(&slop_env_mutex);
}

int system(const char *command)
{
    sigset_t child_signal;
    sigset_t old_mask;
    int status = -1;

    if (command == NULL)
        return access(SLOP_SHELL, X_OK) == 0;

    /* A handler for SIGCHLD could otherwise take the status of the shell. */
    (void)sigemptyset(&child_signal);
    (void)sigaddset(&child_signal, SIGCHLD);
    if (sigprocmask(SIG_BLOCK, &child_signal, &old_mask) != 0)
        return -1;
    ignore_signals();
    pid_t pid = fork();
    if (pid == 0) {
        /* "--": the command may begin with a minus sign. */
        char *const argv[] = {"slopsh", "-c", "--", (char *)command, NULL};

        (void)sigaction(SIGINT, &old_interrupt, NULL);
        (void)sigaction(SIGQUIT, &old_quit, NULL);
        (void)sigprocmask(SIG_SETMASK, &old_mask, NULL);
        (void)execve(SLOP_SHELL, argv, environ);
        _exit(127);
    }
    if (pid > 0) {
        while (waitpid(pid, &status, 0) < 0) {
            if (errno != EINTR) {
                status = -1;
                break;
            }
        }
    }
    int error = errno;
    restore_signals();
    (void)sigprocmask(SIG_SETMASK, &old_mask, NULL);
    errno = error;
    return status;
}
