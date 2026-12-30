/* Mutexes for programs (POSIX), over the private futex lock of mutex.c (sloplibc-007). */

#include <errno.h>
#include <pthread.h>

#include "mutex.h"

static struct slop_mutex *lock_of(pthread_mutex_t *mutex)
{
    return (struct slop_mutex *)&mutex->slop_state;
}

/* Only the owner can see its own ID here, so this needs no lock. */
static int is_mine(pthread_mutex_t *mutex)
{
    return __atomic_load_n(&mutex->slop_owner, __ATOMIC_RELAXED) == pthread_self();
}

static void set_owner(pthread_mutex_t *mutex, pthread_t owner)
{
    __atomic_store_n(&mutex->slop_owner, owner, __ATOMIC_RELAXED);
}

int pthread_mutexattr_init(pthread_mutexattr_t *attr)
{
    attr->slop_type = PTHREAD_MUTEX_DEFAULT;
    return 0;
}

int pthread_mutexattr_destroy(pthread_mutexattr_t *attr)
{
    (void)attr;
    return 0;
}

int pthread_mutexattr_settype(pthread_mutexattr_t *attr, int type)
{
    if (type < PTHREAD_MUTEX_NORMAL || type > PTHREAD_MUTEX_ERRORCHECK)
        return EINVAL;
    attr->slop_type = type;
    return 0;
}

int pthread_mutexattr_gettype(const pthread_mutexattr_t *attr, int *type)
{
    *type = attr->slop_type;
    return 0;
}

int pthread_mutex_init(pthread_mutex_t *mutex, const pthread_mutexattr_t *attr)
{
    *mutex = (pthread_mutex_t)PTHREAD_MUTEX_INITIALIZER;
    if (attr != NULL)
        mutex->slop_type = attr->slop_type;
    return 0;
}

int pthread_mutex_destroy(pthread_mutex_t *mutex)
{
    return __atomic_load_n(&mutex->slop_state, __ATOMIC_RELAXED) != 0 ? EBUSY : 0;
}

static int again(pthread_mutex_t *mutex)
{
    if (mutex->slop_count == ~0U)
        return EAGAIN;
    mutex->slop_count++;
    return 0;
}

int pthread_mutex_lock(pthread_mutex_t *mutex)
{
    if (mutex->slop_type != PTHREAD_MUTEX_NORMAL && is_mine(mutex))
        return mutex->slop_type == PTHREAD_MUTEX_RECURSIVE ? again(mutex) : EDEADLK;
    slop_mutex_lock(lock_of(mutex));
    set_owner(mutex, pthread_self());
    return 0;
}

int pthread_mutex_trylock(pthread_mutex_t *mutex)
{
    if (mutex->slop_type == PTHREAD_MUTEX_RECURSIVE && is_mine(mutex))
        return again(mutex);
    if (!slop_mutex_trylock(lock_of(mutex)))
        return EBUSY;
    set_owner(mutex, pthread_self());
    return 0;
}

int pthread_mutex_unlock(pthread_mutex_t *mutex)
{
    if (!is_mine(mutex))
        return EPERM;
    if (mutex->slop_count != 0) {
        mutex->slop_count--;
        return 0;
    }
    set_owner(mutex, 0);
    slop_mutex_unlock(lock_of(mutex));
    return 0;
}
