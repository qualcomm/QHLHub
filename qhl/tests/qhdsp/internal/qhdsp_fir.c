/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
   qhdsp_fir.c

@brief
   C implementation of FIR routines.

=============================================================================**/

#include <stdint.h>
#include <string.h>
#include <hexagon_protos.h> // intrinsics

// taken from q6basic_op.h
#define   LL_shr(x, n)       (Q6_P_asr_PR((x),(n)))
#define   extract_h(x)       ((int16_t)Q6_R_asrh_R( (x) ))
#define   L_sat(x)           (Q6_R_sat_P( (x) ))
#define   LL_shl(x, n)       (Q6_P_asl_PR((x),(n)))

int32_t fir_f(const float *in_samples, float *delay_line, const float *coefs, uint32_t taps, uint32_t length, float *out_samples)
{
    if(in_samples == NULL || delay_line == NULL || coefs == NULL || taps == 0 || length == 0 || out_samples == NULL)
    {
        return -1;
    }

    float sum;

    for(uint32_t i = 0; i < length; ++i)
    {
        sum = 0;

        //Prepare the delay line
        memmove((void *)&delay_line[1], (const void *)&delay_line[0], (taps-1)*sizeof(float));
        delay_line[0] = in_samples[i];

		//Calculate sum using filter coeffs and delay line values
        for(uint32_t j = 0; j < taps; j++)
        {
            sum += coefs[j] * delay_line[j];
        }

        //Update output for each iteration of block size
        out_samples[i] = sum;
    }
    return 0;
}


int32_t fir_h(int16_t *in_samples, int16_t *coefs, uint32_t taps, uint32_t length, int16_t *out_samples)
{
    if(in_samples == NULL || coefs == NULL || length == 0 || out_samples == NULL)
    {
        return -1;
    }

    int64_t sum;

    for(uint32_t i = 0; i < length; i++)
    {
        sum = 0;
        for(uint32_t j = 0; j < taps; j++)
        {
            sum += coefs[j] * in_samples[i+j];
        }

        sum = LL_shl(sum, 1);
        out_samples[i] = extract_h(L_sat(sum));
    }

    memmove((void *)in_samples, (const void *)&in_samples[taps], (length-1)*sizeof(int16_t));

    return 0;
}
