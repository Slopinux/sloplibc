/*
 * signal, alarm, timers, wait, dup, execv, usleep and system (sloplibc-006). For system this
 * file has its source once more with this program as the shell, because neither the host nor the
 * test image has /bin/slopsh.
 */

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "libc-test.h"

static const char *shell_path;
#define SLOP_SHELL shell_path
#define system system_with_test_shell
int system(const char *command);
#include "system.c"
#undef system

#define HOLD_FD 20

static volatile sig_atomic_t caught;

static void on_signal(int sig)
{
    caught = caught * 100 + sig;
}

static int is_blocked(int sig)
{
    sigset_t mask;

    return sigprocmask(SIG_SETMASK, NULL, &mask) == 0 && sigismember(&mask, sig) == 1;
}

static void (*handler_of(int sig))(int)
{
    struct sigaction now;

    return sigaction(sig, NULL, &now) == 0 ? now.sa_handler : SIG_ERR;
}

/* What this program does as `slopsh -c -- COMMAND`. */
int libc_test_shell(const char *command)
{
    if (strcmp(command, "exit 7") == 0)
        return 7;
    if (strcmp(command, "-minus") == 0)
        return 8;
    if (strcmp(command, "die") == 0)
        (void)kill(getpid(), SIGKILL);
    if (strcmp(command, "signals") == 0)
        return handler_of(SIGINT) == SIG_DFL && handler_of(SIGQUIT) == SIG_IGN &&
               !is_blocked(SIGCHLD) && getenv("SLOP_TEST_SYSTEM") != NULL ? 9 : 1;
    if (strcmp(command, "interrupt") == 0) /* as if the user pressed ^C and ^\ */
        return kill(getppid(), SIGINT) == 0 && kill(getppid(), SIGQUIT) == 0 &&
               kill(getppid(), SIGUSR1) == 0 ? 10 : 1;
    if (strcmp(command, "sleep") == 0)
        return usleep(20000) == 0 ? 11 : 1;
    char byte;
    if (strcmp(command, "hold") == 0) /* until the caller writes to the pipe */
        return read(HOLD_FD, &byte, 1) == 1 ? 12 : 1;
    return 99;
}

static int exits_with(const char *command, int code)
{
    int status = system_with_test_shell(command);

    return status != -1 && WIFEXITED(status) && WEXITSTATUS(status) == code;
}

static void *run_commands(void *arg)
{
    for (int i = 0; i < 8; i++) {
        if (!exits_with("sleep", 11))
            return NULL;
    }
    return arg;
}

static void *run_hold(void *arg)
{
    return exits_with("hold", 12) ? arg : NULL;
}

/* A command that ends must not give ^C back to the caller while another one runs. */
static void test_two_commands(void)
{
    static int fds[2]; /* static: GCC's analyzer loses track of it */
    static int hold;
    pthread_t thread;
    void *result = NULL;

    if (pipe(fds) != 0 || (hold = dup2(fds[0], HOLD_FD)) != HOLD_FD ||
        pthread_create(&thread, NULL, run_hold, &hold) != 0) {
        expect(0, "start a command in another thread");
        return;
    }
    for (int i = 0; i < 5000 && handler_of(SIGINT) != SIG_IGN; i++)
        (void)usleep(1000);
    expect(exits_with("exit 7", 7) && handler_of(SIGINT) == SIG_IGN,
           "SIGINT stays ignored until the last command ends");
    expect(write(fds[1], "x", 1) == 1 && pthread_join(thread, &result) == 0 && result == &hold &&
           handler_of(SIGINT) == on_signal, "the last command restores SIGINT");
    expect(close(fds[0]) == 0 && close(fds[1]) == 0 && close(hold) == 0, "close the pipe");
}

static void test_system_call(const char *binary)
{
    pthread_t threads[3];
    int good = 1;
    int status;

    /* A shell starts a program in the background with both ignored. */
    void (*interrupt)(int) = signal(SIGINT, SIG_DFL);
    void (*quit)(int) = signal(SIGQUIT, SIG_DFL);

    shell_path = "no-such-shell";
    expect(system_with_test_shell(NULL) == 0 && exits_with("exit 7", 127), "system without a shell");
    shell_path = binary;
    expect(system_with_test_shell(NULL) == 1, "system(NULL) finds the shell");
    expect(exits_with("exit 7", 7) && exits_with("-minus", 8), "system returns the status");
    status = system_with_test_shell("die");
    expect(WIFSIGNALED(status) && WTERMSIG(status) == SIGKILL, "system reports a signal");

    expect(setenv("SLOP_TEST_SYSTEM", "1", 1) == 0 && signal(SIGINT, on_signal) == SIG_DFL &&
           signal(SIGQUIT, SIG_IGN) == SIG_DFL && exits_with("signals", 9),
           "the command has the caller's environment, ignored signals and mask");
    caught = 0;
    expect(signal(SIGQUIT, on_signal) == SIG_IGN && signal(SIGUSR1, on_signal) == SIG_DFL &&
           exits_with("interrupt", 10) && caught == SIGUSR1,
           "^C and ^\\ are for the command, another signal is for the caller");
    expect(handler_of(SIGINT) == on_signal && handler_of(SIGQUIT) == on_signal && !is_blocked(SIGCHLD),
           "system restores the signals");

    test_two_commands();
    for (int i = 0; i < 3; i++)
        good &= pthread_create(&threads[i], NULL, run_commands, &good) == 0;
    for (int i = 0; i < 3; i++) {
        void *result = NULL;

        good &= pthread_join(threads[i], &result) == 0 && result == &good;
    }
    expect(good && handler_of(SIGINT) == on_signal && handler_of(SIGQUIT) == on_signal,
           "system in several threads restores the signals in the end");
    expect(signal(SIGINT, interrupt) == on_signal && signal(SIGQUIT, quit) == on_signal &&
           signal(SIGUSR1, SIG_DFL) == on_signal && unsetenv("SLOP_TEST_SYSTEM") == 0, "clean up");

    expect(signal(SIGCHLD, SIG_IGN) == SIG_DFL, "ignore SIGCHLD");
    errno = 0;
    expect(system_with_test_shell("exit 7") == -1 && errno == ECHILD,
           "system cannot get the status if SIGCHLD is ignored");
    expect(signal(SIGCHLD, SIG_DFL) == SIG_IGN, "restore SIGCHLD");
}

static void test_signal_function(void)
{
    errno = 0;
    expect(signal(SIGKILL, SIG_IGN) == SIG_ERR && errno == EINVAL && signal(0, SIG_DFL) == SIG_ERR,
           "signal refuses SIGKILL and 0");
    struct sigaction now = {0};
    caught = 0;
    expect(signal(SIGUSR2, on_signal) == SIG_DFL && sigaction(SIGUSR2, NULL, &now) == 0 &&
           now.sa_flags == SA_RESTART && raise(SIGUSR2) == 0 && raise(SIGUSR2) == 0 &&
           caught == 1212, "the handler of signal stays installed");
    expect(signal(SIGUSR2, SIG_DFL) == on_signal, "signal returns the old handler");
}

static void test_timers(void)
{
    struct itimerval once = {{0, 0}, {0, 20000}};
    struct itimerval left = {{1, 1}, {1, 1}};
    struct itimerval bad = {{0, 0}, {0, 1000000}};
    struct timespec start, end;

    caught = 0;
    expect(alarm(100) == 0 && alarm(50) >= 99 && alarm(0) >= 49 && alarm(0) == 0,
           "alarm returns the seconds that were left");
    expect(signal(SIGALRM, on_signal) == SIG_DFL && setitimer(ITIMER_REAL, &once, NULL) == 0,
           "start a timer");
    errno = 0;
    expect(pause() == -1 && errno == EINTR && caught == SIGALRM && getitimer(ITIMER_REAL, &left) == 0 &&
           left.it_value.tv_sec == 0 && left.it_value.tv_usec == 0 && left.it_interval.tv_sec == 0,
           "pause waits for the timer");
    errno = 0;
    expect(setitimer(ITIMER_REAL, &bad, NULL) == -1 && errno == EINVAL && getitimer(9, &left) == -1,
           "setitimer and getitimer report errors");
    expect(clock_gettime(CLOCK_MONOTONIC, &start) == 0 && usleep(30000) == 0 &&
           clock_gettime(CLOCK_MONOTONIC, &end) == 0 &&
           (end.tv_sec - start.tv_sec) * 1000000000 + end.tv_nsec - start.tv_nsec >= 30000000,
           "usleep sleeps long enough");
    errno = 0;
    expect(setitimer(ITIMER_REAL, &once, &left) == 0 && usleep(4000000) == -1 && errno == EINTR,
           "a signal ends usleep");
    expect(signal(SIGALRM, SIG_DFL) == on_signal, "restore SIGALRM");
}

static void test_process_functions(const char *binary)
{
    int status = 0;
    pid_t parent = getpid();
    pid_t child = fork();

    if (child == 0)
        _exit(getppid() == parent ? 21 : 1);
    expect(child > 0 && wait(&status) == child && WIFEXITED(status) && WEXITSTATUS(status) == 21,
           "wait, and getppid in the child");
    errno = 0;
    expect(wait(NULL) == -1 && errno == ECHILD, "wait without a child");

    static int fd, closed = -1; /* static: GCC's analyzer then leaves them alone */
    fd = dup(1);
    expect(fd > 2 && fcntl(fd, F_GETFD) == 0 && close(fd) == 0, "dup");
    errno = 0;
    fd = dup(closed);
    expect(fd == -1 && errno == EBADF, "dup of no descriptor");

    child = fork();
    if (child == 0) {
        char *const argv[] = {"shell", "-c", "--", "exit 7", NULL};

        (void)execv(binary, argv);
        _exit(1);
    }
    expect(child > 0 && waitpid(child, &status, 0) == child && WIFEXITED(status) &&
           WEXITSTATUS(status) == 7, "execv");
    char *const none[] = {"x", NULL};
    errno = 0;
    expect(execv("no-such-program", none) == -1 && errno == ENOENT && setenv("SLOP_A", "b", 1) == 0 &&
           unsetenv("SLOP_A") == 0, "a failed execv releases the environment");
}

void test_system(const char *binary)
{
    test_signal_function();
    test_timers();
    test_process_functions(binary);
    test_system_call(binary);
}
