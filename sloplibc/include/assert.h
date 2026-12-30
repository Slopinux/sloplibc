/* Diagnostics (C17 7.2). Without a guard: each inclusion follows NDEBUG as it is then. A
 * failure writes the condition and its place to standard error and calls abort. */
#undef assert
#ifdef NDEBUG
#define assert(condition) ((void)0)
#else
#define assert(condition) \
    ((condition) ? (void)0 : slop_assert_failed(#condition, __FILE__, __LINE__, __func__))
#endif

#ifndef SLOP_ASSERT_H
#define SLOP_ASSERT_H

#define static_assert _Static_assert

void slop_assert_failed(const char *condition, const char *file, int line,
                        const char *function) __attribute__((__noreturn__));

#endif
