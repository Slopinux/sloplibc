#ifndef SLOP_PTHREAD_H
#define SLOP_PTHREAD_H

#include <stddef.h>

/* Native static x86_64 ABI. Errors are positive numbers, not -1 and errno.
 * Join or detach each joinable thread exactly once. */
typedef unsigned long pthread_t;
typedef struct {
    size_t stack_size;
    size_t guard_size;
    int detach_state;
    void *stack_addr;
} pthread_attr_t;
#define PTHREAD_CREATE_JOINABLE 0
#define PTHREAD_CREATE_DETACHED 1
#define PTHREAD_STACK_MIN 16384UL

int pthread_attr_init(pthread_attr_t *attr);
int pthread_attr_destroy(pthread_attr_t *attr);
int pthread_attr_setstacksize(pthread_attr_t *attr, size_t size);
int pthread_attr_getstacksize(const pthread_attr_t *attr, size_t *size);
/* Current worker only; kernel-created initial stack has no known bounds. */
int pthread_getattr_np(pthread_t thread, pthread_attr_t *attr);
int pthread_attr_getstack(const pthread_attr_t *attr, void **base, size_t *size);
int pthread_attr_setguardsize(pthread_attr_t *attr, size_t size);
int pthread_attr_getguardsize(const pthread_attr_t *attr, size_t *size);
int pthread_attr_setdetachstate(pthread_attr_t *attr, int state);
int pthread_attr_getdetachstate(const pthread_attr_t *attr, int *state);
int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                   void *(*run)(void *), void *arg);
pthread_t pthread_self(void);
int pthread_equal(pthread_t a, pthread_t b);
int pthread_join(pthread_t thread, void **result);
int pthread_detach(pthread_t thread);
void pthread_exit(void *result) __attribute__((__noreturn__));

/* One thread at a time. There are no condition variables, so waiting for another thread needs
 * pthread_join, a pipe or the like. A normal mutex that its owner locks again waits for ever;
 * a recursive one counts, and an error-checking one gives EDEADLK. Unlocking a mutex of another
 * thread gives EPERM. Not shared between processes. */
typedef struct {
    int slop_state;
    int slop_type;
    unsigned int slop_count;
    pthread_t slop_owner;
} pthread_mutex_t;
typedef struct {
    int slop_type;
} pthread_mutexattr_t;
#define PTHREAD_MUTEX_INITIALIZER {0, 0, 0, 0}
#define PTHREAD_MUTEX_NORMAL     0
#define PTHREAD_MUTEX_RECURSIVE  1
#define PTHREAD_MUTEX_ERRORCHECK 2
#define PTHREAD_MUTEX_DEFAULT    PTHREAD_MUTEX_NORMAL

int pthread_mutexattr_init(pthread_mutexattr_t *attr);
int pthread_mutexattr_destroy(pthread_mutexattr_t *attr);
int pthread_mutexattr_settype(pthread_mutexattr_t *attr, int type);
int pthread_mutexattr_gettype(const pthread_mutexattr_t *attr, int *type);
int pthread_mutex_init(pthread_mutex_t *mutex, const pthread_mutexattr_t *attr);
int pthread_mutex_destroy(pthread_mutex_t *mutex);
int pthread_mutex_lock(pthread_mutex_t *mutex);
int pthread_mutex_trylock(pthread_mutex_t *mutex); /* EBUSY */
int pthread_mutex_unlock(pthread_mutex_t *mutex);

/* Keys are process-wide; each thread starts with NULL for every key. */
typedef unsigned int pthread_key_t;
#define PTHREAD_KEYS_MAX 128
#define PTHREAD_DESTRUCTOR_ITERATIONS 4

int pthread_key_create(pthread_key_t *key, void (*destructor)(void *));
/* Deletion and replacement never call a destructor. The caller owns cleanup. */
int pthread_key_delete(pthread_key_t key);
int pthread_setspecific(pthread_key_t key, const void *value);
void *pthread_getspecific(pthread_key_t key);

#endif
