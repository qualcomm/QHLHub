/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_sin_ahf.c

@brief
    HVX function that computes the sin function of given angle.

    Function prototype
        int32_t qhmath_hvx_sin_ahf(__fp16 *input,
                                  __fp16 *output, uint32_t size);

=============================================================================**/

#if __HVX_ARCH__ >= 68 && __HVX_ARCH__ < 79

#include "qhmath_hvx.h"
#include "hvx_internal.h"
#include <hexagon_types.h>
#include <stddef.h>
#include "qhmath_hvx_vector.h"

#define BLOCK_SIZE       (8*1024/VLEN)  /* vector chunks */
#define L2FETCH_AHEAD    (BLOCK_SIZE)



/**
 * @brief       Polynomial approximation of sin(x) function.
 * @param[in]   input   Input array of elements in IEEE 16-bit floating-point format.
 * @param[out]  output  Output array of elements in IEEE 16-bit floating-point format.
 * @param[in]   size  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */
int32_t qhmath_hvx_sin_ahf(__fp16 *restrict input, __fp16 *restrict output, uint32_t size)
{
    HVX_Vector *input_v_ptr = (HVX_Vector *) input;;
    HVX_UVector *output_v_ptr = (HVX_UVector *) output;
    HVX_Vector slinep, slinec, sline, sout;
    HVX_Vector one = Q6_Vh_vsplat_R(0x3C00), zero = Q6_V_vzero();;
    HVX_DV dline, dout;
    int32_t block, l2fetch_block;
    int32_t leftover = size & 63;
    int32_t vectors_in_rounddown = size / 64;
    int32_t leftover_size = leftover * sizeof(__fp16);

    /* Check input arguments. Return error status if some argument has invalid value */
    if ((input == 0) || (output == 0) || (size == 0))
    {
        return -1;
    }

    /*
     * If input data is not aligned to HVX vector size, compose aligned vectors
     * from data loaded in slinep and slinec
     */
    slinep = *input_v_ptr++;

    /*
     * Handle number of whole vectors in input data.
     * Don't process last vector in order to avoid out-of-boundary load.
     */
    for (int32_t i = vectors_in_rounddown - 1; i > 0; i -= BLOCK_SIZE)
    {
        block = Q6_R_min_RR(i, BLOCK_SIZE);
        l2fetch_block = Q6_R_min_RR(i - L2FETCH_AHEAD, BLOCK_SIZE);

        if (l2fetch_block > 0)
        {
            l2fetch(input_v_ptr + L2FETCH_AHEAD, VLEN, VLEN, l2fetch_block, 0);
        }

        /* Process one vector at a time */
        for (int32_t j = 0; j < block; ++j)
        {
            slinec = *input_v_ptr++;

            /* Compose vector of input data from slinec and slinep */
            sline = Q6_V_valign_VVR(slinec, slinep, (size_t)input);

            dline.VV = Q6_Wqf32_vmpy_VhfVhf(sline, one);
            dout.V.lo = Q6_Vqf32_vadd_VsfVsf(qhmath_hvx_sin_vf(Q6_Vsf_equals_Vqf32(dline.V.lo)), zero);
            dout.V.hi = Q6_Vqf32_vadd_VsfVsf(qhmath_hvx_sin_vf(Q6_Vsf_equals_Vqf32(dline.V.hi)), zero);

            /* Store results to the output buffer and convert from qf16 to hf */
            sout = Q6_Vhf_equals_Wqf32(dout.VV);

            *output_v_ptr++ = sout;

            /* Prepare sline_prev for next iteration */
            slinep = slinec;
        }
    }

    /* Handle last whole vector from input data */
    if (vectors_in_rounddown > 0)
    {
        slinec = is_aligned(input_v_ptr, VLEN) && leftover == 0 ? slinep : *input_v_ptr++;
        sline = Q6_V_valign_VVR(slinec, slinep, (size_t)input);

        dline.VV = Q6_Wqf32_vmpy_VhfVhf(sline, one);

        dout.V.lo = Q6_Vqf32_vadd_VsfVsf(qhmath_hvx_sin_vf(Q6_Vsf_equals_Vqf32(dline.V.lo)), zero);
        dout.V.hi = Q6_Vqf32_vadd_VsfVsf(qhmath_hvx_sin_vf(Q6_Vsf_equals_Vqf32(dline.V.hi)), zero);

        /* Store results to the output buffer and convert from qf16 to hf */
        sout = Q6_Vhf_equals_Wqf32(dout.VV);
        /* Convert from qf32 to hf, store output and go to handle leftover */
        *output_v_ptr++ = sout;

        slinep = slinec;
    }

    /* Handle leftover elements */
    if (leftover > 0)
    {
        slinec = (is_in_one_chunk(input_v_ptr, leftover_size, VLEN)
                      ? slinep
                      : *input_v_ptr++);

        sline = Q6_V_valign_VVR(slinec, slinep, (size_t)input);

        dline.VV = Q6_Wqf32_vmpy_VhfVhf(sline, one);

        dout.V.lo = Q6_Vqf32_vadd_VsfVsf(qhmath_hvx_sin_vf(Q6_Vsf_equals_Vqf32(dline.V.lo)), zero);
        dout.V.hi = Q6_Vqf32_vadd_VsfVsf(qhmath_hvx_sin_vf(Q6_Vsf_equals_Vqf32(dline.V.hi)), zero);

        /* Store results to the output buffer and convert from qf16 to hf */
        sout = Q6_Vhf_equals_Wqf32(dout.VV);

        /* Store output */
        vstu_variable(output_v_ptr, leftover_size, sout);
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 && __HVX_ARCH__ < 79 */
