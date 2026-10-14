/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_atan_af.c

@brief
    Calculate polynomial approximation of the function below in
    floating-point arithmetic using HVX instructions.

    Function: atan(x)

    Function is approximated in specified input range from -16.0 to 16.0,
    where inputs and outputs are arrays of 32-bit float values.

    Approximation is performed using the following method:

    1) Input range is split into 16 equidistant segments
    2) For each segment, Numpy’s polynomial package is used to find the best
       polynomial approximation of order N with the corresponding C0, C1, ..., Cn.
    3) VLUT instructions are used to select appropriate coefficients for each input sample
    4) Horner's method is used to compute polynomial values:
       f(x) = ((((Cn*x + Cn-1)*x + Cn-2)*x + ...)*x + C1)*x + C0

    Linear interpolation is done from the values -90.0 to -16.0 and 16.0 to 90.0

    Beyond the input values +-90.0 the function is capped to +-pi/2 respectively

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include "qhmath_hvx.h"
#include "hvx_internal.h"
#include <hexagon_types.h>
#include "qhmath_hvx_vector.h"
#include <stddef.h>

#define BLOCK_SIZE       (8*1024/VLEN)  /* vector chunks */
#define L2FETCH_AHEAD    (BLOCK_SIZE)


/**
 * @brief       Polynomial approximation of atan(x) function.
 * @param[in]   input   Input array of elements in IEEE 32-bit floating-point format.
 * @param[out]  output  Output array of elements in IEEE 32-bit floating-point format.
 * @param[in]   length  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */
int32_t qhmath_hvx_atan_af(float *restrict input, float *restrict output, uint32_t size)
{
    HVX_Vector *input_v_ptr;
    HVX_UVector *output_v_ptr;

    HVX_Vector slinep;
    HVX_Vector slinec;
    HVX_Vector sline;
    int32_t block, l2fetch_block;
    int32_t leftover = size & 31;
    int32_t vectors_in_rounddown = size / 32;
    int32_t leftover_size = leftover * sizeof(float);

    /* Check input arguments. Return error status if some argument has invalid value */
    if ((input == 0) || (output == 0) || (size == 0))
    {
        return -1;
    }

    input_v_ptr = (HVX_Vector *) input;
    output_v_ptr = (HVX_UVector *) output;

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
            sline = Q6_V_valign_VVR(slinec, slinep, (size_t) input);

            /* Store results to the output buffer and convert from qf32 to sf */
            *((HVX_UVector *)(output_v_ptr++)) = qhmath_hvx_atan_vf(sline);

            /* Prepare slinep for next iteration */
            slinep = slinec;
        }
    }

    /* Handle last whole vector from input data */
    if (vectors_in_rounddown > 0)
    {
        slinec = is_aligned(input_v_ptr, VLEN) && leftover == 0 ? slinep : *input_v_ptr++;
        sline = Q6_V_valign_VVR(slinec, slinep, (size_t) input);

        /* Convert from qf32 to sf, store output and go to handle leftover */
        *((HVX_UVector *)(output_v_ptr++)) = qhmath_hvx_atan_vf(sline);

        slinep = slinec;
    }

    /* Handle leftover elements */
    if (leftover > 0)
    {
        slinec = (is_in_one_chunk(input_v_ptr, leftover_size, VLEN)
                   ? slinep
                   : *input_v_ptr++);

        sline = Q6_V_valign_VVR(slinec, slinep, (size_t) input);

        /* Store output */
        vstu_variable(output_v_ptr, leftover_size, qhmath_hvx_atan_vf(sline));
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
