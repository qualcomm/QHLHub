/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_lms_ahf.c

@brief
    Performs adaptive filter with least mean square (LMS) algorithm.

    Function prototype
        int16_t qhdsp_hvx_lms_ahf(__fp16 *input, __fp16 *ydes,
                                  __fp16 *rate, uint32_t taps,
                                  __fp16 *states, __fp16 *coeffs,
                                  __fp16 *error, __fp16 *output,
                                  uint32_t length);

@note
    States and coeffs have to be taps size and aligned to VLEN bytes.

=============================================================================**/

#if __HVX_ARCH__ >= 68 && __HVX_ARCH__ < 79

#include <stddef.h>
#include "qhdsp_hvx.h"
#include "hvx_internal.h"

#define MAX_FETCH (8*1024/VLEN)

int16_t qhdsp_hvx_lms_ahf(
    __fp16 *restrict input,
    __fp16 *restrict ydes,
    __fp16 *rate,
    uint32_t taps,
    __fp16 *restrict states,
    __fp16 *restrict coeffs,
    __fp16 *restrict error,
    __fp16 *restrict output,
    uint32_t length)
{
    if ((input == NULL) || (ydes == NULL) || (states == NULL)
        || (coeffs == NULL) || (error == NULL) || (output == NULL)
        || ((uint32_t) states & (VLEN-1)) || ((uint32_t) coeffs & (VLEN-1)))
    {
        return -1;
    }

    HVX_Vector *sptr = (HVX_Vector *) states;
    HVX_Vector *cptr = (HVX_Vector *) coeffs;
    HVX_Vector sstatep, sstatec, sstate, scoeff;
    HVX_Vector serror, smpy, zero, ssum, srate, sydes, sout;
    HVX_VectorPred leftover_mask;
    __fp16 __attribute__((aligned(VLEN))) tmp_buf[64];
    __fp16 out, err;
    int32_t leftover = taps & 63;
    int32_t vectors_in_rounddown = taps / 64;
    int32_t leftover_size = leftover * sizeof(__fp16);
    int32_t l2fetch_coeffs = taps / 64;
    int32_t l2fetch_inputs = length / 64;

    srate = Q6_Vh_vsplat_R(fp16_to_bits(rate));
    leftover_mask = Q6_Q_vsetq_R(leftover_size);
    zero = Q6_V_vzero();

    // Fetch coefficients.
    if (l2fetch_coeffs != 0 && l2fetch_coeffs <= MAX_FETCH)
    {
        l2fetch(coeffs, VLEN, VLEN, l2fetch_coeffs, 0);
    }

    // Fetch input elements.
    if (l2fetch_inputs != 0 && l2fetch_inputs <= MAX_FETCH)
    {
        l2fetch(input, VLEN, VLEN, l2fetch_inputs, 0);
    }

    for (uint32_t i = 0; i < length; ++i)
    {
        sydes = Q6_Vh_vsplat_R(fp16_to_bits(ydes+i));
        states[0] = input[i];
        ssum = Q6_V_vzero();

        for (uint32_t j = 0; j < vectors_in_rounddown; ++j)
        {
            sstate = sptr[j];
            scoeff = cptr[j];

            smpy = Q6_Vqf16_vmpy_VhfVhf(sstate, scoeff);
            ssum = Q6_Vqf16_vadd_Vqf16Vqf16(ssum, smpy);
        }

        // Handle leftover elements.
        if (leftover > 0)
        {
            sstate = sptr[vectors_in_rounddown];
            scoeff = cptr[vectors_in_rounddown];

            // Fill unused data with zeros.
            sstate = Q6_V_valign_VVR(sstate, zero, leftover_size);
            scoeff = Q6_V_valign_VVR(scoeff, zero, leftover_size);

            smpy = Q6_Vqf16_vmpy_VhfVhf(sstate, scoeff);
            ssum = Q6_Vqf16_vadd_Vqf16Vqf16(ssum, smpy);
        }

        for (int32_t j = 64; j >= 2; j >>= 1)
        {
            ssum = Q6_Vqf16_vadd_Vqf16Vqf16(ssum, Q6_V_vlalign_VVR(ssum, zero, j));
        }

        ssum = Q6_Vhf_equals_Vqf16(ssum);

        *(HVX_Vector *) tmp_buf = ssum;
        out = tmp_buf[63];
        output[i] = out;
        sout = Q6_Vh_vsplat_R(fp16_to_bits(&out));

        serror = Q6_Vqf16_vsub_VhfVhf(sydes, sout);
        serror = Q6_Vhf_equals_Vqf16(serror);
        *(HVX_Vector *) tmp_buf = serror;
        err = tmp_buf[63];
        error[i] = err;

        serror = Q6_Vqf16_vmpy_VhfVhf(serror, srate);
        sstatep = Q6_V_vzero();

        // Update states and coefficients.
        for (uint32_t j = 0; j < vectors_in_rounddown; ++j)
        {
            sstatec = sptr[j];
            scoeff = cptr[j];

            sstate = Q6_V_vlalign_VVI(sstatec, sstatep, 2);
            sptr[j] = sstate;

            smpy = Q6_Vqf16_vmpy_Vqf16Vhf(serror, sstatec);
            scoeff = Q6_Vqf16_vadd_Vqf16Vhf(smpy, scoeff);
            scoeff = Q6_Vhf_equals_Vqf16(scoeff);
            cptr[j] = scoeff;

            sstatep = sstatec;
        }

        // Handle leftover states and coefficients.
        if (leftover > 0)
        {
            sstatec = sptr[vectors_in_rounddown];
            scoeff = cptr[vectors_in_rounddown];

            sstate = Q6_V_vlalign_VVI(sstatec, sstatep, 2);
            Q6_vmem_QRIV(leftover_mask, &sptr[vectors_in_rounddown], sstate);

            smpy = Q6_Vqf16_vmpy_Vqf16Vhf(serror, sstatec);
            scoeff = Q6_Vqf16_vadd_Vqf16Vhf(smpy, scoeff);
            scoeff = Q6_Vhf_equals_Vqf16(scoeff);
            Q6_vmem_QRIV(leftover_mask, &cptr[vectors_in_rounddown], scoeff);
        }
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 && __HVX_ARCH__ < 79 */
