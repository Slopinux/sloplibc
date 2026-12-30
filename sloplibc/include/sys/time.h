#ifndef SLOP_SYS_TIME_H
#define SLOP_SYS_TIME_H

#include <sys/types.h>

/* POSIX <sys/time.h>. select and the fd_set macros do not exist: use poll (poll.h). */
struct timeval {
    time_t tv_sec;
    suseconds_t tv_usec;
};

/* The time of day in microseconds. zone must be NULL; time zones are in time.h. */
int gettimeofday(struct timeval *now, void *zone);
/* Sets the times of the last access and the last change, both to now if times is NULL. */
int utimes(const char *path, const struct timeval times[2]);

/* Timers: when value has passed, a signal comes, and then again after each interval. */
struct itimerval {
    struct timeval it_interval;
    struct timeval it_value;
};
#define ITIMER_REAL    0 /* SIGALRM after real time; alarm (unistd.h) uses the same timer */
#define ITIMER_VIRTUAL 1 /* SIGVTALRM after CPU time of the process itself */
#define ITIMER_PROF    2 /* SIGPROF after CPU time with that of the kernel for it */
int getitimer(int which, struct itimerval *value);
int setitimer(int which, const struct itimerval *value, struct itimerval *old);

#endif
