#ifndef SLOP_SETJMP_H
#define SLOP_SETJMP_H

/*
 * Jumps out of functions (C17 7.13, POSIX). setjmp does not save the signal mask; sigsetjmp
 * does if save_mask is not 0. longjmp may only be used while the function that called setjmp
 * runs, in the same thread. A local variable of that function that changed after setjmp must
 * be volatile, or its value is lost. A jump runs no pthread_exit or atexit handler and does
 * not unwind Rust.
 */
typedef struct {
    unsigned long slop_registers[8]; /* rbx rbp r12 r13 r14 r15 rsp rip */
    unsigned long slop_mask;
    unsigned long slop_mask_saved;
} jmp_buf[1];
typedef jmp_buf sigjmp_buf;

/* GCC and Clang must know that these return more than once. slopcc keeps every variable of a
 * function in one place, so it needs no attribute. */
#ifdef __GNUC__
#define SLOP_RETURNS_TWICE __attribute__((__returns_twice__))
#else
#define SLOP_RETURNS_TWICE
#endif

int setjmp(jmp_buf env) SLOP_RETURNS_TWICE;
int sigsetjmp(sigjmp_buf env, int save_mask) SLOP_RETURNS_TWICE;
#undef SLOP_RETURNS_TWICE

/* setjmp then returns value, or 1 if value is 0. */
void longjmp(jmp_buf env, int value) __attribute__((__noreturn__));
void siglongjmp(sigjmp_buf env, int value) __attribute__((__noreturn__));

#endif
