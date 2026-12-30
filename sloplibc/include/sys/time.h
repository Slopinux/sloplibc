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

#endif
