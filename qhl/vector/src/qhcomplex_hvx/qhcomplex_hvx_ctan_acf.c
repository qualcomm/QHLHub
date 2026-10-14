/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhcomplex_hvx_ctan_acf.c

@brief
    HVX function that computes the complex tangent over the elements of an
    input array of float complex values.

    Function prototype
        int32_t qhcomplex_hvx_ctan_acf(float complex *restrict input,
                                        float complex *restrict output,
                                        uint32_t size)

    Reference C code

       See qhcomplex_ctan_f.S

       d = cos(2x) + cosh(2y)
       ctan(x + iy) = sin(2x)/d + i*sinh(2y)/d

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include <stddef.h>

#include "qhcomplex_hvx.h"
#include "hvx_sf_math.h"

static void ctan_op(HVX_Vector re, HVX_Vector im, HVX_Vector *re_out, HVX_Vector *im_out)
{
    HVX_Vector s2, c2, sh2, ch2;
    HVX_Vector two = hvx_sf_splat(2.0f);

    HVX_Vector re2 = hvx_sf_mul(re, two);
    s2 = qhmath_hvx_sin_vf(re2);
    c2 = qhmath_hvx_cos_vf(re2);
    hvx_sf_sinhcosh(hvx_sf_mul(im, two), &sh2, &ch2);

    /* cosh(2y) >= 1 >= -cos(2x), so d >= 0; it is 0 only at the poles (y = 0, x = pi/2 + k*pi). */
    HVX_Vector inv_d = hvx_sf_recip(Q6_Vsf_vmax_VsfVsf(hvx_sf_add(c2, ch2), hvx_sf_splat(1e-30f)));

    *re_out = hvx_sf_mul(s2, inv_d);
    *im_out = hvx_sf_mul(sh2, inv_d);
}

int32_t qhcomplex_hvx_ctan_acf(float complex *restrict input, float complex *restrict output, uint32_t size)
{
    if ((input == NULL) || (output == NULL) || (size == 0))
    {
        return -1;
    }

    hvx_cf_apply(input, output, size, ctan_op);

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
