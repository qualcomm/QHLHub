/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhcomplex_hvx_csqrt_acf.c

@brief
    HVX function that computes the complex square root over the elements of
    an input array of float complex values.

    Function prototype
        int32_t qhcomplex_hvx_csqrt_acf(float complex *restrict input,
                                         float complex *restrict output,
                                         uint32_t size)

    Reference C code

       See qhcomplex_csqrt_f.S

       t = sqrt((|z| + |x|) / 2)
       x >= 0: csqrt(z) = t + i*y/(2t)
       x <  0: csqrt(z) = |y|/(2t) + i*copysign(t, y)

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include <stddef.h>

#include "qhcomplex_hvx.h"
#include "hvx_sf_math.h"

static void csqrt_op(HVX_Vector re, HVX_Vector im, HVX_Vector *re_out, HVX_Vector *im_out)
{
    HVX_Vector ax = hvx_sf_abs(re);
    HVX_Vector ay = hvx_sf_abs(im);

    /* |z| computed with scaling to avoid overflow/underflow in re^2 + im^2. */
    HVX_Vector m = Q6_Vsf_vmax_VsfVsf(Q6_Vsf_vmax_VsfVsf(ax, ay), hvx_sf_splat(1e-30f));
    HVX_Vector inv_m = hvx_sf_recip(m);
    HVX_Vector a = hvx_sf_mul(ax, inv_m);
    HVX_Vector b = hvx_sf_mul(ay, inv_m);
    HVX_Vector mag = hvx_sf_mul(m, qhmath_hvx_sqrt_vf(hvx_sf_fma(a, a, hvx_sf_mul(b, b))));

    /* Adding |x| (never subtracting) avoids cancellation for either sign of x. */
    HVX_Vector t = qhmath_hvx_sqrt_vf(hvx_sf_mul(hvx_sf_add(mag, ax), hvx_sf_splat(0.5f)));
    HVX_Vector t_safe = Q6_Vsf_vmax_VsfVsf(t, hvx_sf_splat(1e-30f));
    HVX_Vector u = hvx_sf_mul(ay, hvx_sf_recip(hvx_sf_add(t_safe, t_safe)));

    HVX_VectorPred neg = Q6_Q_vcmp_gt_VsfVsf(Q6_V_vzero(), re);
    *re_out = Q6_V_vmux_QVV(neg, u, t);
    *im_out = hvx_sf_copysign(Q6_V_vmux_QVV(neg, t, u), im);
}

int32_t qhcomplex_hvx_csqrt_acf(float complex *restrict input, float complex *restrict output, uint32_t size)
{
    if ((input == NULL) || (output == NULL) || (size == 0))
    {
        return -1;
    }

    hvx_cf_apply(input, output, size, csqrt_op);

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
