/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_lms_ah.c

@brief
    Performs adaptive filter with least mean square (LMS) algorithm.

    Function prototype
        int16_t qhdsp_hvx_lms_ah(int16_t *input, int16_t *ydes,
                                 int16_t rate, uint32_t taps,
                                 int16_t *states, int16_t *coeffs,
                                 int16_t *error, int16_t *output,
                                 uint32_t length);

@note
    States and coeffs have to be taps size and aligned to VLEN bytes.

=============================================================================**/

#include <stddef.h>
#include "hvx_internal.h"

#define MAX_FETCH (8*1024/VLEN)

int16_t qhdsp_hvx_lms_ah(
    int16_t *restrict input,
    int16_t *restrict ydes,
    int16_t rate,
    uint32_t taps,
    int16_t *restrict states,
    int16_t *restrict coeffs,
    int16_t *restrict error,
    int16_t *restrict output,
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
    HVX_Vector sstatep, sstatec, sstate, scoeff, serror, smpy, zero, ssum;
    HVX_VectorPair dsum;
    HVX_VectorPred leftover_mask;
    int16_t __attribute__((aligned(VLEN))) tmp_buf[64];
    int16_t out, err;
    int32_t leftover = taps & 63;
    int32_t vectors_in_rounddown = taps / 64;
    int32_t leftover_size = leftover * sizeof(int16_t);
    int32_t l2fetch_coeffs = taps / 64;
    int32_t l2fetch_inputs = length / 64;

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
        dsum = Q6_W_vzero();
        states[0] = input[i];

        for (uint32_t j = 0; j < vectors_in_rounddown; ++j)
        {
            sstate = sptr[j];
            scoeff = cptr[j];

            dsum = Q6_Ww_vmpyacc_WwVhVh(dsum, sstate, scoeff);
        }

        // Handle leftover elements.
        if (leftover > 0)
        {
            sstate = sptr[vectors_in_rounddown];
            scoeff = cptr[vectors_in_rounddown];

            // Fill unused data with zeros.
            sstate = Q6_V_valign_VVR(sstate, zero, leftover_size);
            scoeff = Q6_V_valign_VVR(scoeff, zero, leftover_size);

            dsum = Q6_Ww_vmpyacc_WwVhVh(dsum, sstate, scoeff);
        }

        ssum = Q6_Vw_vadd_VwVw(Q6_V_hi_W(dsum), Q6_V_lo_W(dsum));

        for (int32_t j = 64; j >= 4; j >>= 1)
        {
            ssum = Q6_Vw_vadd_VwVw(ssum, Q6_V_vlalign_VVR(ssum, zero, j));
        }

        ssum = Q6_Vh_vasr_VwVwR_sat(ssum, ssum, 15);

        *(HVX_Vector *) tmp_buf = ssum;
        out = tmp_buf[63];
        output[i] = out;

        err = Q6_R_sub_RlRl_sat(ydes[i], out);
        error[i] = err;

        err = Q6_R_asrh_R(Q6_R_mpy_RlRl_s1_rnd_sat(err, rate));
        serror = Q6_Vh_vsplat_R(err);
        sstatep = Q6_V_vzero();

        // Update states and coefficients.
        for (uint32_t j = 0; j < vectors_in_rounddown; ++j)
        {
            sstatec = sptr[j];
            scoeff = cptr[j];

            sstate = Q6_V_vlalign_VVI(sstatec, sstatep, 2);
            sptr[j] = sstate;

            smpy = Q6_Vh_vmpy_VhVh_s1_rnd_sat(serror, sstatec);
            scoeff = Q6_Vh_vadd_VhVh(scoeff, smpy);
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

            smpy = Q6_Vh_vmpy_VhVh_s1_rnd_sat(serror, sstatec);
            scoeff = Q6_Vh_vadd_VhVh(scoeff, smpy);
            Q6_vmem_QRIV(leftover_mask, &cptr[vectors_in_rounddown], scoeff);
        }
    }

    return 0;
}
