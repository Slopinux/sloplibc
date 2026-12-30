/*
 * setjmp, sigsetjmp, longjmp and siglongjmp for <setjmp.h>, whose jmp_buf has eight registers, the
 * signal mask at 64 and whether that is saved at 72. The SysV ABI lets a function
 * change every other register, and the mode bits of mxcsr and of the x87 control word are not
 * part of what C17 7.13.2.1 restores. No shadow stack has to be unwound: a process
 * gets one only if it asks the kernel, and the startup code never does.
 */
#include "slop_syscall.h"

        .text
        .globl setjmp
        .type setjmp, @function
setjmp:
        movq    $0, 72(%rdi)
.Lsave:
        movq    %rbx, (%rdi)
        movq    %rbp, 8(%rdi)
        movq    %r12, 16(%rdi)
        movq    %r13, 24(%rdi)
        movq    %r14, 32(%rdi)
        movq    %r15, 40(%rdi)
        leaq    8(%rsp), %rdx           /* rsp as it is after the return */
        movq    %rdx, 48(%rdi)
        movq    (%rsp), %rdx            /* the return address */
        movq    %rdx, 56(%rdi)
        xorl    %eax, %eax
        ret
        .size setjmp, . - setjmp

        .globl sigsetjmp
        .type sigsetjmp, @function
sigsetjmp:
        testl   %esi, %esi
        jz      setjmp
        movq    $1, 72(%rdi)
        movq    %rdi, %r8               /* a system call keeps r8 */
        leaq    64(%rdi), %rdx          /* the old mask */
        xorl    %esi, %esi              /* no new one */
        xorl    %edi, %edi
        movl    $8, %r10d
        movl    $SLOP_SYS_rt_sigprocmask, %eax
        syscall
        movq    %r8, %rdi
        jmp     .Lsave
        .size sigsetjmp, . - sigsetjmp

        .globl longjmp
        .type longjmp, @function
        .globl siglongjmp
        .type siglongjmp, @function
longjmp:
siglongjmp:
        cmpq    $0, 72(%rdi)
        je      .Lrestore
        movq    %rdi, %r8
        movq    %rsi, %r9
        leaq    64(%rdi), %rsi
        movl    $2, %edi                /* SIG_SETMASK */
        xorl    %edx, %edx
        movl    $8, %r10d
        movl    $SLOP_SYS_rt_sigprocmask, %eax
        syscall
        movq    %r8, %rdi
        movq    %r9, %rsi
.Lrestore:
        movl    %esi, %eax
        testl   %eax, %eax
        jnz     .Lvalue
        movl    $1, %eax
.Lvalue:
        movq    (%rdi), %rbx
        movq    8(%rdi), %rbp
        movq    16(%rdi), %r12
        movq    24(%rdi), %r13
        movq    32(%rdi), %r14
        movq    40(%rdi), %r15
        movq    48(%rdi), %rsp
        jmp     *56(%rdi)
        .size longjmp, . - longjmp
        .size siglongjmp, . - siglongjmp
        .section .note.GNU-stack, "", @progbits
