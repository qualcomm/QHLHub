/*
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/* Minimal math.h for the Hexagon build.
   The host glibc <math.h> pulls in a long chain of aarch64-specific
   headers (SVE types, __aarch64_vector_pcs__, and function-form
   declarations for isinf/isnan that collide with qhmath.h macros).
   The QHL sources only use a handful of libm functions, so provide a
   trimmed-down header that avoids the collision entirely.

   Soft-float libm symbols are resolved by the fastrpc shell at load
   time, matching the SDK build. */

#ifndef _HEXAGON_SHIM_MATH_H
#define _HEXAGON_SHIM_MATH_H

#ifdef __cplusplus
extern "C" {
#endif

#ifndef M_PI
# define M_PI      3.14159265358979323846
#endif
#ifndef M_PI_2
# define M_PI_2    1.57079632679489661923
#endif
#ifndef M_PI_4
# define M_PI_4    0.78539816339744830962
#endif
#ifndef M_E
# define M_E       2.7182818284590452354
#endif
#ifndef M_LN2
# define M_LN2     0.69314718055994530942
#endif
#ifndef M_LOG2E
# define M_LOG2E   1.4426950408889634074
#endif
#ifndef M_SQRT2
# define M_SQRT2   1.41421356237309504880
#endif
#ifndef NAN
# define NAN       __builtin_nanf("")
#endif
#ifndef INFINITY
# define INFINITY  __builtin_inff()
#endif
#ifndef HUGE_VAL
# define HUGE_VAL  __builtin_huge_val()
#endif
#ifndef HUGE_VALF
# define HUGE_VALF __builtin_huge_valf()
#endif

double sin(double);
double cos(double);
double tan(double);
double asin(double);
double acos(double);
double atan(double);
double atan2(double, double);
double sinh(double);
double cosh(double);
double tanh(double);
double exp(double);
double exp2(double);
double log(double);
double log2(double);
double log10(double);
double pow(double, double);
double sqrt(double);
double fabs(double);
double floor(double);
double ceil(double);
double round(double);
double trunc(double);
double fmod(double, double);
double copysign(double, double);
double hypot(double, double);
double ldexp(double, int);
double frexp(double, int *);
double modf(double, double *);
int    __finite(double);
int    __isinf(double);
int    __isnan(double);

float sinf(float);
float cosf(float);
float tanf(float);
float asinf(float);
float acosf(float);
float atanf(float);
float atan2f(float, float);
float sinhf(float);
float coshf(float);
float tanhf(float);
float expf(float);
float exp2f(float);
float logf(float);
float log2f(float);
float log10f(float);
float powf(float, float);
float sqrtf(float);
float fabsf(float);
float floorf(float);
float ceilf(float);
float roundf(float);
float truncf(float);
float fmodf(float, float);
float copysignf(float, float);
float hypotf(float, float);
float ldexpf(float, int);
float frexpf(float, int *);
float modff(float, float *);

#ifdef __cplusplus
}
#endif

#endif /* _HEXAGON_SHIM_MATH_H */
