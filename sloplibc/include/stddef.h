#ifndef SLOP_STDDEF_H
#define SLOP_STDDEF_H

/*
 * Slopinux freestanding <stddef.h>. The underlying types come from the compiler,
 * not from a host header; Slopinux owns the definitions.
 */

typedef __SIZE_TYPE__ size_t;
typedef __PTRDIFF_TYPE__ ptrdiff_t;
/* The type of L'x' and L"x" in the x86_64 SysV ABI. */
typedef int wchar_t;
/* As aligned as any scalar type (C17 7.19). */
typedef struct {
    long long slop_integer;
    long double slop_floating;
} max_align_t;

#define NULL ((void *)0)
#define offsetof(type, member) __builtin_offsetof(type, member)

#endif
