/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_lms_aw.c

@brief
    Performs adaptive filter with least mean square (LMS) algorithm.

    Function prototype
        int16_t qhdsp_hvx_lms_aw(int32_t *input, int32_t *ydes,
                                 int32_t rate, uint32_t taps,
                                 int32_t *states, int32_t *coeffs,
                                 int32_t *error, int32_t *output,
                                 uint32_t length);

@note
    States and coeffs have to be taps size and aligned to VLEN bytes.

=============================================================================**/

#include <stddef.h>
#include "hvx_internal.h"

#define MAX_FETCH (8*1024/VLEN)

int16_t qhdsp_hvx_lms_aw(
    int32_t *restrict input,
    int32_t *restrict ydes,
    int32_t rate,
    uint32_t taps,
    int32_t *restrict states,
    int32_t *restrict coeffs,
    int32_t *restrict error,
    int32_t *restrict output,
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
    HVX_Vector serror, smpy, zero, ssum, srate;
    HVX_VectorPred leftover_mask;
    int32_t __attribute__((aligned(VLEN))) tmp_buf[32];
    int32_t out, err;
    int32_t leftover = taps & 31;
    int32_t vectors_in_rounddown = taps / 32;
    int32_t leftover_size = leftover * sizeof(int32_t);
    int32_t l2fetch_coeffs = taps / 32;
    int32_t l2fetch_inputs = length / 32;

    srate = Q6_V_vsplat_R(rate);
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
        states[0] = input[i];
        ssum = Q6_V_vzero();

        for (uint32_t j = 0; j < vectors_in_rounddown; ++j)
        {
            sstate = sptr[j];
            scoeff = cptr[j];

            smpy = Q6_Vw_vmpy_VwVw_s1_rnd_sat(sstate, scoeff);
            ssum = Q6_Vw_vadd_VwVw(ssum, smpy);
        }

        // Handle leftover elements.
        if (leftover > 0)
        {
            sstate = sptr[vectors_in_rounddown];
            scoeff = cptr[vectors_in_rounddown];

            // Fill unused data with zeros.
            sstate = Q6_V_valign_VVR(sstate, zero, leftover_size);
            scoeff = Q6_V_valign_VVR(scoeff, zero, leftover_size);

            smpy = Q6_Vw_vmpy_VwVw_s1_rnd_sat(sstate, scoeff);
            ssum = Q6_Vw_vadd_VwVw(ssum, smpy);
        }

        for (int32_t j = 64; j >= 4; j >>= 1)
        {
            ssum = Q6_Vw_vadd_VwVw(ssum, Q6_V_vlalign_VVR(ssum, zero, j));
        }

        *(HVX_Vector *) tmp_buf = ssum;
        out = tmp_buf[31];
        output[i] = out;

        err = Q6_R_sub_RR_sat(ydes[i], out);
        serror = Q6_V_vsplat_R(err);
        error[i] = err;

        serror = Q6_Vw_vmpy_VwVw_s1_rnd_sat(serror, srate);
        sstatep = Q6_V_vzero();

        // Update states and coefficients.
        for (uint32_t j = 0; j < vectors_in_rounddown; ++j)
        {
            sstatec = sptr[j];
            scoeff = cptr[j];

            sstate = Q6_V_vlalign_VVI(sstatec, sstatep, 4);
            sptr[j] = sstate;

            smpy = Q6_Vw_vmpy_VwVw_s1_rnd_sat(serror, sstatec);
            scoeff = Q6_Vw_vadd_VwVw_sat(scoeff, smpy);
            cptr[j] = scoeff;

            sstatep = sstatec;
        }

        // Handle leftover states and coefficients.
        if (leftover > 0)
        {
            sstatec = sptr[vectors_in_rounddown];
            scoeff = cptr[vectors_in_rounddown];

            sstate = Q6_V_vlalign_VVI(sstatec, sstatep, 4);
            Q6_vmem_QRIV(leftover_mask, &sptr[vectors_in_rounddown], sstate);

            smpy = Q6_Vw_vmpy_VwVw_s1_rnd_sat(serror, sstatec);
            scoeff = Q6_Vw_vadd_VwVw_sat(scoeff, smpy);
            Q6_vmem_QRIV(leftover_mask, &cptr[vectors_in_rounddown], scoeff);
        }
    }

    return 0;
}
