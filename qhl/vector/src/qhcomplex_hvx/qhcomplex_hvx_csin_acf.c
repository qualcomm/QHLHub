/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhcomplex_hvx_csin_acf.c

@brief
    HVX function that computes the complex sine over the elements of an
    input array of float complex values.

    Function prototype
        int32_t qhcomplex_hvx_csin_acf(float complex *restrict input,
                                        float complex *restrict output,
                                        uint32_t size)

    Reference C code

       See qhcomplex_csin_f.S

       csin(x + iy) = sin(x)*cosh(y) + i*cos(x)*sinh(y)

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include <stddef.h>

#include "qhcomplex_hvx.h"
#include "hvx_sf_math.h"

static void csin_op(HVX_Vector re, HVX_Vector im, HVX_Vector *re_out, HVX_Vector *im_out)
{
    HVX_Vector s, c, sh, ch;

    s = qhmath_hvx_sin_vf(re);
    c = qhmath_hvx_cos_vf(re);
    hvx_sf_sinhcosh(im, &sh, &ch);

    *re_out = hvx_sf_mul(s, ch);
    *im_out = hvx_sf_mul(c, sh);
}

int32_t qhcomplex_hvx_csin_acf(float complex *restrict input, float complex *restrict output, uint32_t size)
{
    if ((input == NULL) || (output == NULL) || (size == 0))
    {
        return -1;
    }

    hvx_cf_apply(input, output, size, csin_op);

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
