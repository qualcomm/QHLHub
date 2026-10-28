/*
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/

#ifndef _HVX_SF_MATH_H
#define _HVX_SF_MATH_H

#if __HVX_ARCH__ >= 68

#include <string.h>
#include <hexagon_types.h>
#include <hexagon_protos.h>
#include "hvx_internal.h"
#include "qhmath_hvx_vector.h"

#define HVX_SF_SIGN_MASK   0x80000000
#define HVX_SF_ABS_MASK    0x7FFFFFFF
#define HVX_SF_RECIP_SEED  0x7EF311C3  /* bit-trick seed for 1/x, max rel. error ~12% */

static HVX_INLINE_ALWAYS HVX_Vector hvx_sf_splat(float f)
{
    union { float f; int32_t i; } u;
    u.f = f;
    return Q6_V_vsplat_R(u.i);
}

static HVX_INLINE_ALWAYS HVX_Vector hvx_sf_mul(HVX_Vector a, HVX_Vector b)
{
    return Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(a, b));
}

static HVX_INLINE_ALWAYS HVX_Vector hvx_sf_add(HVX_Vector a, HVX_Vector b)
{
    return Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_VsfVsf(a, b));
}

static HVX_INLINE_ALWAYS HVX_Vector hvx_sf_sub(HVX_Vector a, HVX_Vector b)
{
    return Q6_Vsf_equals_Vqf32(Q6_Vqf32_vsub_VsfVsf(a, b));
}

/* a * b + c */
static HVX_INLINE_ALWAYS HVX_Vector hvx_sf_fma(HVX_Vector a, HVX_Vector b, HVX_Vector c)
{
    return hvx_sf_add(hvx_sf_mul(a, b), c);
}

static HVX_INLINE_ALWAYS HVX_Vector hvx_sf_abs(HVX_Vector x)
{
    return Q6_V_vand_VV(x, Q6_V_vsplat_R(HVX_SF_ABS_MASK));
}

/* |mag| with the sign of sgn */
static HVX_INLINE_ALWAYS HVX_Vector hvx_sf_copysign(HVX_Vector mag, HVX_Vector sgn)
{
    return Q6_V_vor_VV(hvx_sf_abs(mag), Q6_V_vand_VV(sgn, Q6_V_vsplat_R(HVX_SF_SIGN_MASK)));
}

/* 1/d via bit-trick seed + 3 Newton-Raphson steps (~1 ulp). d must be non-zero. */
static HVX_INLINE_ALWAYS HVX_Vector hvx_sf_recip(HVX_Vector d)
{
    HVX_Vector sign = Q6_V_vand_VV(d, Q6_V_vsplat_R(HVX_SF_SIGN_MASK));
    HVX_Vector a = hvx_sf_abs(d);
    HVX_Vector two = hvx_sf_splat(2.0f);
    HVX_Vector r = Q6_Vw_vsub_VwVw(Q6_V_vsplat_R(HVX_SF_RECIP_SEED), a);

    r = hvx_sf_mul(r, hvx_sf_sub(two, hvx_sf_mul(a, r)));
    r = hvx_sf_mul(r, hvx_sf_sub(two, hvx_sf_mul(a, r)));
    r = hvx_sf_mul(r, hvx_sf_sub(two, hvx_sf_mul(a, r)));

    return Q6_V_vor_VV(r, sign);
}

static HVX_INLINE_ALWAYS HVX_Vector hvx_sf_div(HVX_Vector n, HVX_Vector d)
{
    return hvx_sf_mul(n, hvx_sf_recip(d));
}

/* atan2(y, x) in [-pi, pi]. atan is evaluated on min/max(|x|, |y|) in [0, 1],
 * then folded into the correct octant and quadrant. */
static HVX_INLINE_ALWAYS HVX_Vector hvx_sf_atan2(HVX_Vector y, HVX_Vector x)
{
    HVX_Vector zero = Q6_V_vzero();
    HVX_Vector ax = hvx_sf_abs(x);
    HVX_Vector ay = hvx_sf_abs(y);
    HVX_Vector mx = Q6_Vsf_vmax_VsfVsf(Q6_Vsf_vmax_VsfVsf(ax, ay), hvx_sf_splat(1e-30f));
    HVX_Vector mn = Q6_Vsf_vmin_VsfVsf(ax, ay);

    HVX_Vector r = qhmath_hvx_atan_vf_finite_range(hvx_sf_mul(mn, hvx_sf_recip(mx)));

    r = Q6_V_vmux_QVV(Q6_Q_vcmp_gt_VsfVsf(ay, ax), hvx_sf_sub(hvx_sf_splat(1.57079632679f), r), r);
    r = Q6_V_vmux_QVV(Q6_Q_vcmp_gt_VsfVsf(zero, x), hvx_sf_sub(hvx_sf_splat(3.14159265359f), r), r);

    return hvx_sf_copysign(r, y);
}

/* sinh(x) and cosh(x) from exp(|x|). For |x| < 0.5 sinh uses a Taylor series,
 * since (e - 1/e)/2 loses precision to cancellation there. */
static  HVX_INLINE_ALWAYS void hvx_sf_sinhcosh(HVX_Vector x, HVX_Vector *sh_out, HVX_Vector *ch_out)
{
    HVX_Vector half = hvx_sf_splat(0.5f);
    HVX_Vector ax = hvx_sf_abs(x);
    HVX_Vector e = qhmath_hvx_exp_vf(ax);
    HVX_Vector ei = hvx_sf_recip(e);

    HVX_Vector ch = hvx_sf_mul(half, hvx_sf_add(e, ei));
    HVX_Vector sh_big = hvx_sf_copysign(hvx_sf_mul(half, hvx_sf_sub(e, ei)), x);

    HVX_Vector z = hvx_sf_mul(x, x);
    HVX_Vector p = hvx_sf_splat(2.7557319223985890653e-6f);     /* 1/9! */
    p = hvx_sf_fma(p, z, hvx_sf_splat(1.9841269841269841270e-4f));     /* 1/7! */
    p = hvx_sf_fma(p, z, hvx_sf_splat(8.3333333333333333333e-3f));     /* 1/5! */
    p = hvx_sf_fma(p, z, hvx_sf_splat(1.6666666666666666667e-1f));     /* 1/3! */
    HVX_Vector sh_small = hvx_sf_fma(hvx_sf_mul(p, z), x, x);

    *sh_out = Q6_V_vmux_QVV(Q6_Q_vcmp_gt_VsfVsf(half, ax), sh_small, sh_big);
    *ch_out = ch;
}

/* Loads nbytes (1..VLEN) from src with any alignment, without reading past
 * src + nbytes; remaining lanes are zero. */
static HVX_INLINE_ALWAYS HVX_Vector hvx_vload_partial(const void *src, uint32_t nbytes)
{
    qhl_hvx_vector_array buf;
    buf.vector = Q6_V_vzero();
    memcpy(buf.float32_array, src, nbytes);
    return buf.vector;
}

/* Elementwise operation on 16 complex values held as separate re/im vectors. */
typedef void (*hvx_cf_op_t)(HVX_Vector re, HVX_Vector im, HVX_Vector *re_out, HVX_Vector *im_out);

/* Applies op over size interleaved float complex values, 16 per iteration.
 * No alignment requirement; the tail never accesses memory past size. */
static HVX_INLINE_ALWAYS void hvx_cf_apply(const _Complex float *input, _Complex float *output,
                                           uint32_t size, hvx_cf_op_t op)
{
    const HVX_UVector *src = (const HVX_UVector *)input;
    HVX_UVector *dst = (HVX_UVector *)output;
    uint32_t blocks = size / 16;
    uint32_t tail_bytes = (size % 16) * (uint32_t)sizeof(_Complex float);
    HVX_Vector re, im;

    for (uint32_t i = 0; i < blocks; i++)
    {
        HVX_Vector v0 = *src++;
        HVX_Vector v1 = *src++;

        HVX_VectorPair deint = Q6_W_vdeal_VVR(v1, v0, -4);
        op(Q6_V_lo_W(deint), Q6_V_hi_W(deint), &re, &im);

        HVX_VectorPair out = Q6_W_vshuff_VVR(im, re, -4);
        *dst++ = Q6_V_lo_W(out);
        *dst++ = Q6_V_hi_W(out);
    }

    if (tail_bytes > 0)
    {
        HVX_Vector v0 = hvx_vload_partial(src, tail_bytes > VLEN ? VLEN : tail_bytes);
        HVX_Vector v1 = tail_bytes > VLEN ? hvx_vload_partial(src + 1, tail_bytes - VLEN) : Q6_V_vzero();

        HVX_VectorPair deint = Q6_W_vdeal_VVR(v1, v0, -4);
        op(Q6_V_lo_W(deint), Q6_V_hi_W(deint), &re, &im);

        vstdu_variable(dst, tail_bytes, Q6_W_vshuff_VVR(im, re, -4));
    }
}

#endif /* __HVX_ARCH__ >= 68 */

#endif /* _HVX_SF_MATH_H */
