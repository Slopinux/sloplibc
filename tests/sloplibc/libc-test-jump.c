/* setjmp, longjmp, sigsetjmp and siglongjmp (sloplibc-006). */

#include <pthread.h>
#include <setjmp.h>
#include <signal.h>
#include <stddef.h>
#include <unistd.h>

#include "libc-test.h"

static jmp_buf place;
static volatile int opaque; /* what the compiler cannot know */

__attribute__((noinline)) static int deep(int levels, int value)
{
    volatile char frame[200];

    frame[levels % 200] = (char)value;
    if (levels == 0) {
        if (opaque >= 0) /* always; GCC warns about a recursion that never returns */
            longjmp(place, value);
        return 0;
    }
    return deep(levels - 1, value) + frame[levels % 200];
}

static void test_values(void)
{
    volatile int calls = 0;
    int result = setjmp(place);

    calls++;
    if (calls == 1)
        (void)deep(50, 7);
    if (calls == 2) {
        expect(result == 7, "longjmp gives its value to setjmp");
        (void)deep(0, 0);
    }
    if (calls == 3) {
        expect(result == 1, "longjmp with 0 gives 1");
        longjmp(place, -5);
    }
    expect(calls == 4 && result == -5, "setjmp returns as often as longjmp is called");
}

/* More values than there are registers that a call keeps, and all of them are needed after it. */
static void test_variables(void)
{
    int a = opaque + 1, b = opaque + 2, c = opaque + 3, d = opaque + 4, e = opaque + 5;
    int f = opaque + 6, g = opaque + 7, h = opaque + 8, i = opaque + 9;
    double x = opaque + 0.5;
    long double y = opaque + 0.25L;
    volatile int changed = 1;

    if (setjmp(place) == 0) {
        /* Other values that want the same registers and the same places on the stack. */
        int j = opaque + 10, k = opaque + 20, l = opaque + 30, m = opaque + 40, n = opaque + 50;
        double z = opaque + 9.5;

        changed = 2;
        while (opaque < 3) {
            opaque++;
            j += k; k += l; l += m; m += n; n += j;
            z += j;
        }
        changed += (j ^ k ^ l ^ m ^ n) == 12345 && z == 1.5;
        opaque = 0;
        (void)deep(5, 3);
    }
    expect(a == 1 && b == 2 && c == 3 && d == 4 && e == 5 && f == 6 && g == 7 && h == 8 && i == 9 &&
           x == 0.5 && y == 0.25L, "variables that did not change keep their value");
    expect(changed == 2, "a volatile variable has its last value");
}

static int usr1_is_blocked(void)
{
    sigset_t mask;

    return sigprocmask(SIG_SETMASK, NULL, &mask) == 0 && sigismember(&mask, SIGUSR1) == 1;
}

/* Fills the registers that a call keeps, and never gives them back. */
__attribute__((noinline)) static int spoil(void)
{
    long a = opaque + 91, b = opaque + 92, c = opaque + 93, d = opaque + 94, e = opaque + 95;
    long f = opaque + 96;

    for (int i = 0; i < 3 + opaque; i++) {
        a += usr1_is_blocked() + b;
        b ^= c; c += d; d ^= e; e += f; f -= a;
    }
    longjmp(place, (int)((a ^ b ^ c ^ d ^ e ^ f) & 1) + 1);
}

/* Through a pointer the compiler does not know setjmp, and keeps values in registers. So they
 * are right only if longjmp restores each register. */
static void test_registers(void)
{
    int (*volatile hidden)(jmp_buf) = setjmp;
    long a = opaque + 11, b = opaque + 12, c = opaque + 13, d = opaque + 14, e = opaque + 15;
    long f = opaque + 16;

    if (hidden(place) == 0)
        (void)spoil();
    expect(a == 11 && b == 12 && c == 13 && d == 14 && e == 15 && f == 16,
           "longjmp restores the registers");
}

static void jump_out(int sig)
{
    siglongjmp(place, sig);
}

static void leave(int sig)
{
    longjmp(place, sig);
}

static void test_signal_mask(void)
{
    struct sigaction action = {.sa_handler = jump_out};
    sigset_t usr1;
    volatile int rounds = 0;
    int result;

    (void)sigemptyset(&usr1);
    (void)sigaddset(&usr1, SIGUSR1);
    expect(sigaction(SIGUSR1, &action, NULL) == 0, "install the handler that jumps");
    result = sigsetjmp(place, 1);
    if (result == 0 || (result == SIGUSR1 && rounds < 100)) {
        rounds++;
        (void)raise(SIGUSR1);
        expect(0, "the handler does not return");
    }
    expect(result == SIGUSR1 && rounds == 100 && !usr1_is_blocked(),
           "siglongjmp leaves a handler and restores the mask, many times");

    result = sigsetjmp(place, 0);
    if (result == 0)
        (void)raise(SIGUSR1);
    expect(result == SIGUSR1 && usr1_is_blocked(), "sigsetjmp without the mask leaves it alone");
    action.sa_handler = leave;
    expect(sigprocmask(SIG_UNBLOCK, &usr1, NULL) == 0 && sigaction(SIGUSR1, &action, NULL) == 0,
           "unblock the signal");
    result = setjmp(place);
    if (result == 0)
        (void)raise(SIGUSR1);
    expect(result == SIGUSR1 && usr1_is_blocked(), "setjmp does not save the mask");
    action.sa_handler = SIG_DFL;
    expect(sigprocmask(SIG_UNBLOCK, &usr1, NULL) == 0 && sigaction(SIGUSR1, &action, NULL) == 0,
           "clean up the signal");

    /* The other direction: the mask had the signal, and siglongjmp blocks it again. */
    expect(sigprocmask(SIG_BLOCK, &usr1, NULL) == 0, "block the signal");
    if (sigsetjmp(place, 9) == 0) {
        expect(sigprocmask(SIG_UNBLOCK, &usr1, NULL) == 0 && !usr1_is_blocked(), "unblock it");
        siglongjmp(place, 1);
    }
    expect(usr1_is_blocked() && sigprocmask(SIG_UNBLOCK, &usr1, NULL) == 0,
           "siglongjmp blocks what was blocked");
}

static void *jump_in_thread(void *arg)
{
    jmp_buf own;
    volatile int rounds = 0;

    if (setjmp(own) < 1000) {
        rounds++;
        longjmp(own, rounds);
    }
    return rounds == 1000 ? arg : NULL;
}

void test_jumps(void)
{
    pthread_t threads[2];
    int good = 1;

    test_values();
    test_variables();
    test_registers();
    test_signal_mask();
    for (int i = 0; i < 2; i++)
        good &= pthread_create(&threads[i], NULL, jump_in_thread, &good) == 0;
    for (int i = 0; i < 2; i++) {
        void *result = NULL;

        good &= pthread_join(threads[i], &result) == 0 && result == &good;
    }
    expect(good, "threads jump on their own stacks");
}
