/*
 * rand and srand (C17 7.22.2): SplitMix64 as published by Steele, Lea and Flood ("Fast splittable
 * pseudorandom number generators", 2014), of which the upper 31 bits are used. One atomic
 * addition is the whole shared state, so threads never get the same step twice.
 */

#include <stdlib.h>

static unsigned long state = 1; /* as after srand(1) */

int rand(void)
{
    unsigned long x = __atomic_add_fetch(&state, 0x9e3779b97f4a7c15UL, __ATOMIC_RELAXED);

    x = (x ^ x >> 30) * 0xbf58476d1ce4e5b9UL;
    x = (x ^ x >> 27) * 0x94d049bb133111ebUL;
    x ^= x >> 31;
    return (int)(x >> 33);
}

void srand(unsigned int seed)
{
    __atomic_store_n(&state, (unsigned long)seed, __ATOMIC_RELAXED);
}
