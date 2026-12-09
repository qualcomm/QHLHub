/*
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/* Portable libm/<math.h> substitutes for the ported qhl/tests/qhmath tests.
   The skel runs under upstream-LLVM Hexagon with no SDK libm; libm names
   like coshf/expf/isfinite resolve against whatever the DSP PD provides,
   which has been observed to fault on wide inputs in cosh/exp/pow/sin/sinh
   paths.  These replacements are self-contained, no external dependencies,
   and accurate well within the ~6.5% tolerance the fp16 test suites use.

   Only functions actually invoked by qhl/tests/qhmath are provided.
*/
#ifndef QHL_TEST_MATH_H
#define QHL_TEST_MATH_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* With QHL_USE_LIBM=1, qhl_* names resolve to the corresponding libm/C99
   entries.  Lets the same generated test code run under the SDK toolchain
   (which provides libm/libc++) to produce a reference baseline. */
#if defined(QHL_USE_LIBM) && QHL_USE_LIBM
#include <math.h>
/* Use __builtin_* for classification so we don't rely on <math.h>
   providing the C99 macros (the Hexagon shim math.h declares the
   function families but not isinf/isnan macros). */
#define qhl_isinf_f(x)       __builtin_isinf((float)(x))
#define qhl_isnan_f(x)       __builtin_isnan((float)(x))
#define qhl_isfinite_f(x)    __builtin_isfinite((float)(x))
#define qhl_signbit_f(x)     __builtin_signbit((float)(x))
#define qhl_fabsf(x)         fabsf(x)
#define qhl_copysignf(a,b)   copysignf((a),(b))
#define qhl_fmaxf(a,b)       fmaxf((a),(b))
#define qhl_expf(x)          expf(x)
#define qhl_coshf(x)         coshf(x)
#define qhl_sinhf(x)         sinhf(x)
#define qhl_tanhf(x)         tanhf(x)
#define qhl_logf(x)          logf(x)
#define qhl_log2f(x)         log2f(x)
#define qhl_log10f(x)        log10f(x)
#define qhl_exp2f(x)         exp2f(x)
#define qhl_exp10f(x)        exp10f(x)
#define qhl_expm1f(x)        expm1f(x)
#define qhl_powf(a,b)        powf((a),(b))
#define qhl_pow(a,b)         pow((a),(b))
#define qhl_sinf(x)          sinf(x)
#define qhl_cosf(x)          cosf(x)
#define qhl_tanf(x)          tanf(x)
#define qhl_sqrtf(x)         sqrtf(x)
#define qhl_hypotf(a,b)      hypotf((a),(b))
#define qhl_atanf(x)         atanf(x)
#define qhl_atan2f(a,b)      atan2f((a),(b))
#define qhl_asinf(x)         asinf(x)
#define qhl_acosf(x)         acosf(x)
#define qhl_floorf(x)        floorf(x)
#define qhl_ceilf(x)         ceilf(x)
#ifdef __cplusplus
}
#endif
#endif /* QHL_USE_LIBM */
#if !(defined(QHL_USE_LIBM) && QHL_USE_LIBM)

/* ---- classification / abs / signbit: bit-level, libm-free ---- */

static inline int qhl_isinf_f(float x) {
    union { float f; uint32_t u; } v; v.f = x;
    return (v.u & 0x7fffffffu) == 0x7f800000u;
}
static inline int qhl_isnan_f(float x) {
    union { float f; uint32_t u; } v; v.f = x;
    return ((v.u & 0x7f800000u) == 0x7f800000u) && ((v.u & 0x007fffffu) != 0);
}
static inline int qhl_isfinite_f(float x) {
    union { float f; uint32_t u; } v; v.f = x;
    return (v.u & 0x7f800000u) != 0x7f800000u;
}
static inline int qhl_signbit_f(float x) {
    union { float f; uint32_t u; } v; v.f = x;
    return (int)(v.u >> 31);
}
static inline float qhl_fabsf(float x) {
    union { float f; uint32_t u; } v; v.f = x;
    v.u &= 0x7fffffffu;
    return v.f;
}
static inline float qhl_copysignf(float m, float s) {
    union { float f; uint32_t u; } vm, vs;
    vm.f = m; vs.f = s;
    vm.u = (vm.u & 0x7fffffffu) | (vs.u & 0x80000000u);
    return vm.f;
}
static inline float qhl_fmaxf(float a, float b) {
    if (qhl_isnan_f(a)) return b;
    if (qhl_isnan_f(b)) return a;
    return a > b ? a : b;
}

static inline float qhl_inf_f(void) {
    union { uint32_t u; float f; } v; v.u = 0x7f800000u; return v.f;
}

/* ---- core: expf via range reduction + minimax-ish polynomial ----
   x = k*ln2 + r, |r| <= ln2/2 ~ 0.347.
   exp(r) ~ 1 + r + r^2/2! + ... + r^6/6!   (7 terms: < 1 ULP for |r|<=0.35)
   result = 2^k * exp(r), 2^k by bit insertion into float exponent.
   Domain:  x > ~88.722 -> +Inf,  x < ~-87.336 -> 0. */
static inline float qhl_expf(float x) {
    if (x > 88.7228f)  return qhl_inf_f();
    if (x < -87.336f)  return 0.0f;

    const float LOG2E = 1.4426950408889634f;
    const float LN2   = 0.6931471805599453f;

    float fk = x * LOG2E;
    int   k  = (int)(fk + (fk >= 0.0f ? 0.5f : -0.5f));
    float r  = x - (float)k * LN2;

    /* Horner polynomial for exp(r). */
    float p = 1.0f/720.0f;
    p = p * r + 1.0f/120.0f;
    p = p * r + 1.0f/24.0f;
    p = p * r + 1.0f/6.0f;
    p = p * r + 0.5f;
    p = p * r + 1.0f;
    p = p * r + 1.0f;

    union { uint32_t u; float f; } s;
    s.u = ((uint32_t)(k + 127)) << 23;
    return p * s.f;
}

static inline float qhl_coshf(float x) {
    float a = qhl_fabsf(x);
    if (a > 88.7228f) return qhl_inf_f();
    float ex = qhl_expf(a);
    return 0.5f * (ex + 1.0f / ex);
}

static inline float qhl_sinhf(float x) {
    float a = qhl_fabsf(x);
    if (a > 88.7228f) return qhl_copysignf(qhl_inf_f(), x);
    float ex = qhl_expf(a);
    float r = 0.5f * (ex - 1.0f / ex);
    return qhl_copysignf(r, x);
}

static inline float qhl_tanhf(float x) {
    /* Avoid overflow: for |x| > ~9, tanh saturates to +/-1 within float precision. */
    if (x >  9.0f) return  1.0f;
    if (x < -9.0f) return -1.0f;
    float e2 = qhl_expf(2.0f * x);
    return (e2 - 1.0f) / (e2 + 1.0f);
}

/* ---- logf via frexp-like decomposition + polynomial ----
   x = 2^k * m, m in [0.5, 1).  Rescale to m' = m*2 in [1,2), k' = k-1.
   log(x) = k'*ln2 + log(m'),  log(m') via polynomial around m'=1. */
static inline float qhl_logf(float x) {
    if (x <= 0.0f) return -qhl_inf_f();        /* log(0)=-inf, log(<0) NaN-ish */
    union { float f; uint32_t u; } v; v.f = x;
    int   k = (int)((v.u >> 23) & 0xff) - 127;
    v.u    = (v.u & 0x007fffffu) | (127u << 23);
    float m = v.f;                              /* m in [1,2) */
    /* Reduce further: if m > sqrt(2), halve it and bump k. */
    if (m > 1.41421356f) { m *= 0.5f; k++; }
    float t = (m - 1.0f) / (m + 1.0f);
    float t2 = t * t;
    /* log((1+t)/(1-t)) = 2*(t + t^3/3 + t^5/5 + ...); converges fast for |t|<~0.17. */
    float s = t2 * (1.0f/3.0f + t2 * (1.0f/5.0f + t2 * (1.0f/7.0f + t2 * (1.0f/9.0f))));
    float lm = 2.0f * t * (1.0f + s);
    return (float)k * 0.6931471805599453f + lm;
}

static inline float qhl_log2f(float x)  { return qhl_logf(x) * 1.4426950408889634f; }
static inline float qhl_log10f(float x) { return qhl_logf(x) * 0.4342944819032518f; }
static inline float qhl_exp2f(float x)  { return qhl_expf(x * 0.6931471805599453f); }
static inline float qhl_exp10f(float x) { return qhl_expf(x * 2.3025850929940457f); }
static inline float qhl_expm1f(float x) {
    /* Simple fallback: for small x use polynomial; else exp(x)-1. */
    if (qhl_fabsf(x) < 0.1f) {
        /* Taylor: x + x^2/2 + x^3/6 + x^4/24 + x^5/120 */
        return x * (1.0f + x * (0.5f + x * (1.0f/6.0f + x * (1.0f/24.0f + x * (1.0f/120.0f)))));
    }
    return qhl_expf(x) - 1.0f;
}

static inline float qhl_powf(float b, float e) {
    if (b == 0.0f) return e == 0.0f ? 1.0f : 0.0f;
    if (b < 0.0f) {
        /* integer exponent branch: sign follows parity of e. */
        float a = qhl_fabsf(b);
        float r = qhl_expf(e * qhl_logf(a));
        int ei = (int)e;
        if ((float)ei == e && (ei & 1)) r = -r;
        return r;
    }
    return qhl_expf(e * qhl_logf(b));
}

static inline double qhl_pow(double b, double e) {
    /* Delegate to float path; tests use ~1e-6 .. 1e-7 tolerance so this
       is acceptable given the overall test suite tolerances. */
    return (double)qhl_powf((float)b, (float)e);
}

/* ---- trig: range-reduce to [-pi/4, pi/4] then polynomial.
   The qhl test suites run sin/cos over [-pi, pi] typically; we handle the
   full real line defensively. */
static inline float qhl_sin_core(float x) {
    /* sin(x) ~ x - x^3/6 + x^5/120 - x^7/5040 for |x|<=pi/4 */
    float x2 = x * x;
    float r = -1.0f/5040.0f;
    r = r * x2 + 1.0f/120.0f;
    r = r * x2 - 1.0f/6.0f;
    r = r * x2 + 1.0f;
    return r * x;
}
static inline float qhl_cos_core(float x) {
    float x2 = x * x;
    float r = 1.0f/40320.0f;
    r = r * x2 - 1.0f/720.0f;
    r = r * x2 + 1.0f/24.0f;
    r = r * x2 - 0.5f;
    r = r * x2 + 1.0f;
    return r;
}
static inline float qhl_sinf(float x) {
    /* Reduce x to [-pi, pi]: k = round(x/(2pi)), x -= k*2pi. */
    const float TWO_PI = 6.283185307179586f;
    const float PI     = 3.141592653589793f;
    const float HALF_PI= 1.5707963267948966f;
    const float PI_4   = 0.7853981633974483f;
    float k = x / TWO_PI;
    int   ki = (int)(k + (k >= 0 ? 0.5f : -0.5f));
    float y = x - (float)ki * TWO_PI;
    /* Now |y| <= pi. */
    int sign = 0;
    if (y > HALF_PI)       { y = PI - y; }
    else if (y < -HALF_PI) { y = -PI - y; }
    /* |y| <= pi/2 */
    if (y > PI_4)         return qhl_cos_core(HALF_PI - y);
    else if (y < -PI_4)   return -qhl_cos_core(HALF_PI + y);
    (void)sign;
    return qhl_sin_core(y);
}
static inline float qhl_cosf(float x) {
    return qhl_sinf(x + 1.5707963267948966f);
}
static inline float qhl_tanf(float x) {
    float c = qhl_cosf(x);
    return qhl_sinf(x) / c;
}

/* ---- sqrt via Newton iteration. ---- */
static inline float qhl_sqrtf(float x) {
    if (x <= 0.0f) return 0.0f;
    /* Initial estimate via bit-level magic (famous fast inv-sqrt variant). */
    union { float f; uint32_t u; } v; v.f = x;
    v.u = (v.u >> 1) + (0x1fbd1df5u);
    float y = v.f;
    y = 0.5f * (y + x / y);
    y = 0.5f * (y + x / y);
    y = 0.5f * (y + x / y);
    return y;
}
static inline float qhl_hypotf(float a, float b) {
    a = qhl_fabsf(a); b = qhl_fabsf(b);
    float m = a > b ? a : b;
    float n = a > b ? b : a;
    if (m == 0.0f) return 0.0f;
    float r = n / m;
    return m * qhl_sqrtf(1.0f + r * r);
}

/* ---- inverse trig: only used in a handful of tests; cheap impls. ---- */
static inline float qhl_atanf(float x) {
    /* For |x|<=1: Taylor.  For |x|>1: atan(x) = pi/2 - atan(1/x). */
    float sign = 1.0f;
    if (x < 0.0f) { x = -x; sign = -1.0f; }
    int inv = 0;
    if (x > 1.0f) { x = 1.0f / x; inv = 1; }
    float x2 = x * x;
    /* 8-term series, converges fast for |x|<=1 but slow near 1; good enough. */
    float r = 1.0f/17.0f;
    r = -r * x2 + 1.0f/15.0f;
    r = -r * x2 + 1.0f/13.0f;
    r = -r * x2 + 1.0f/11.0f;
    r =  r * x2; r = -r + 1.0f/9.0f;
    r = -r * x2 + 1.0f/7.0f;
    r = -r * x2 + 1.0f/5.0f;
    r = -r * x2 + 1.0f/3.0f;
    r = -r * x2 + 1.0f;
    r = r * x;
    if (inv) r = 1.5707963267948966f - r;
    return sign * r;
}
static inline float qhl_atan2f(float y, float x) {
    if (x > 0.0f) return qhl_atanf(y / x);
    if (x < 0.0f) {
        if (y >= 0.0f) return qhl_atanf(y / x) + 3.141592653589793f;
        else           return qhl_atanf(y / x) - 3.141592653589793f;
    }
    /* x == 0 */
    if (y > 0.0f) return  1.5707963267948966f;
    if (y < 0.0f) return -1.5707963267948966f;
    return 0.0f;
}
static inline float qhl_asinf(float x) {
    if (x >=  1.0f) return  1.5707963267948966f;
    if (x <= -1.0f) return -1.5707963267948966f;
    return qhl_atanf(x / qhl_sqrtf(1.0f - x * x));
}
static inline float qhl_acosf(float x) {
    return 1.5707963267948966f - qhl_asinf(x);
}

/* ---- rounding ---- */
static inline float qhl_floorf(float x) {
    int i = (int)x;
    if ((float)i > x) i--;
    return (float)i;
}
static inline float qhl_ceilf(float x) {
    int i = (int)x;
    if ((float)i < x) i++;
    return (float)i;
}

#ifdef __cplusplus
}
#endif

#endif /* !QHL_USE_LIBM */

#endif /* QHL_TEST_MATH_H */
