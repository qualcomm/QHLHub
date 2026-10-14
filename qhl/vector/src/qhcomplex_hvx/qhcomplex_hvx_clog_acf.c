/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhcomplex_hvx_clog_acf.c

@brief
    HVX function that computes the complex natural (base-e) logarithm over
    the elements of an input array of float complex values.

    Function prototype
        int32_t qhcomplex_hvx_clog_acf(float complex *restrict input,
                                        float complex *restrict output,
                                        uint32_t size)

    Reference C code

       See qhcomplex_clog_f.S

       clog(x + iy) = log(|x + iy|) + i*atan2(y, x)

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include <stddef.h>

#include "qhcomplex_hvx.h"
#include "hvx_sf_math.h"

static void clog_op(HVX_Vector re, HVX_Vector im, HVX_Vector *re_out, HVX_Vector *im_out)
{
    /* log|z| = 0.5 * log(re^2 + im^2), scaled by max(|re|,|im|) to avoid overflow. */
    HVX_Vector m = Q6_Vsf_vmax_VsfVsf(Q6_Vsf_vmax_VsfVsf(hvx_sf_abs(re), hvx_sf_abs(im)),
                                      hvx_sf_splat(1e-30f));
    HVX_Vector inv_m = hvx_sf_recip(m);
    HVX_Vector a = hvx_sf_mul(re, inv_m);
    HVX_Vector b = hvx_sf_mul(im, inv_m);
    HVX_Vector s = hvx_sf_fma(a, a, hvx_sf_mul(b, b));

    *re_out = hvx_sf_fma(qhmath_hvx_log_vf(s), hvx_sf_splat(0.5f), qhmath_hvx_log_vf(m));
    *im_out = hvx_sf_atan2(im, re);
}

int32_t qhcomplex_hvx_clog_acf(float complex *restrict input, float complex *restrict output, uint32_t size)
{
    if ((input == NULL) || (output == NULL) || (size == 0))
    {
        return -1;
    }

    hvx_cf_apply(input, output, size, clog_op);

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
