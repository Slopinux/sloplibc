/*
 * The exact functions of math.c for float (C17 7.12). Every float is a double, and the exact result
 * of these functions for floats is a float again, so nothing is rounded twice.
 */

#include <math.h>

union float_bits {
    float f;
    unsigned int u;
};

float fabsf(float x)
{
    union float_bits v = {x};

    v.u &= 0x7fffffffU;
    return v.f;
}

float copysignf(float x, float y)
{
    union float_bits v = {x};
    union float_bits sign = {y};

    v.u = (v.u & 0x7fffffffU) | (sign.u & 0x80000000U);
    return v.f;
}

float floorf(float x)
{
    return (float)floor(x);
}

float ceilf(float x)
{
    return (float)ceil(x);
}

float truncf(float x)
{
    return (float)trunc(x);
}

float roundf(float x)
{
    return (float)round(x);
}

float fmodf(float x, float y)
{
    return (float)fmod(x, y);
}

float sqrtf(float x)
{
    float r;

    __asm__("sqrtss %1, %0" : "=x"(r) : "x"(x));
    return r;
}

/* A signaling NaN gives a quiet NaN, as in fmin. As a double it would be quiet already. */
static int is_signaling(float x)
{
    union float_bits v = {x};

    return isnan(x) && !(v.u & 0x00400000U);
}

float fminf(float x, float y)
{
    return is_signaling(x) || is_signaling(y) ? x + y : (float)fmin(x, y);
}

float fmaxf(float x, float y)
{
    return is_signaling(x) || is_signaling(y) ? x + y : (float)fmax(x, y);
}
