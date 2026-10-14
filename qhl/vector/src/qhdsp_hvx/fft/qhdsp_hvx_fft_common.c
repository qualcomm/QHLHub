/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
   qhdsp_hvx_fft_common.c

@brief
   Common routines for complex and real HVX implementations of FFT and IFFT.

=============================================================================**/

#include <stdint.h>
#include "qhdsp_hvx_common.h"
#include "qhcomplex.h"
#include "qhmath.h"
#include "hvx_fft_common.h"
#include "qhdsp_hvx_fft_internal.h"

/**
 * @brief           [HVX] Generate twiddle factors for [fixed-point] complex 1D FFT/IFFT functions.
 * @param[in,out]   twiddle - output buffer for storing generated twiddle factors
 * @param[in]       NP - number of points on which FFT/IFFT is performed
 * @param[in]       log2NP - logarithm of power 2 of number of points
 * @return
 * @note
 *                  - Generated twiddle factors are used for both FFT and IFFT.
 *                  - Code doesn't utilize HVX vector instructions/parallelism.
 *                  - twiddle factors format: Q1.14
 *                  - Assumptions:
 *                                  1. twiddle - buffer aligned by VLENbytes
 *                                  2. twiddle buffer size is NP * [4bytes]
 */
void qhdsp_hvx_fft_gen_twiddles_complex_ach(int32_t* twiddle, uint32_t NP, uint32_t log2NP)
{
    uint32_t i, k, k1, k2;

    float complex x[NP / 2 + 1];
    float complex y[NP / 4];
    int32_t fixedPointValue;

    float ar, ai;

    // Generate twiddles
    // arrange in bit reversed order

    // 1st stage - calculate float point values
    for (i = 0; i <= NP / 2; i++)
    {
        k = bitrev(i, log2NP - 1);
        ar =  qhmath_cos_f((double)(k) * 2.0 * M_PI / (double)NP);
        ai = -qhmath_sin_f((double)(k) * 2.0 * M_PI / (double)NP);
        x[i] = ar + 1i * ai;
    }

    for (i = 0; i < NP / 4; i++)
    {
        k1 = bitrev((2 * i)+1, log2NP - 1);
        k2 = bitrev(i, log2NP - 1);
        k = k1 + k2;
        ar =  qhmath_cos_f((double)(k) * 2.0 * M_PI / (double)NP);
        ai = -qhmath_sin_f((double)(k) * 2.0 * M_PI / (double)NP);
        y[i] = ar + 1i * ai;
    }

    // 2nd stage - convert float point values to 16-bit fixed-point values and pack real&imag parts of twiddle factors into one 32bit word - Q1.14 (Q15 / 2.0)
    for (i = 0; i < NP/4; i++)
    {
        twiddle[4*i + 0] = 0x00004000;

        fixedPointValue = create_complex(   (int16_t)(__real__(x[2*i+1])*32768.0/2.0), \
                                            (int16_t)(__imag__(x[2*i+1])*32768.0/2.0));
        twiddle[4*i + 1] = fixedPointValue;

        fixedPointValue = create_complex(   (int16_t)(__real__(x[i])*32768.0/2.0), \
                                            (int16_t)(__imag__(x[i])*32768.0/2.0));
        twiddle[4*i + 2] = fixedPointValue;

        fixedPointValue = create_complex(   (int16_t)(__real__(y[i])*32768.0/2.0), \
                                            (int16_t)(__imag__(y[i])*32768.0/2.0));
        twiddle[4*i + 3] = fixedPointValue;
    }
}

/**
 * @brief           [HVX] Generate twiddle factors for [fixed-point] real 1D FFT/IFFT functions.
 * @param[in,out]   twiddle1 - output buffer for storing generated twiddle factors - for N/2-point complex FFT
 * @param[in,out]   twiddle2 - output buffer for storing generated twiddle factors - for last stage
 * @param[in]       NP - number of points on which FFT/IFFT is performed
 * @param[in]       log2NP - logarithm of power 2 of number of points
 * @note
 *                  - Generated twiddle factors are used for both FFT and IFFT.
 *                  - Code doesn't utilize HVX vector instructions/parallelism.
 *                  - twiddle1 factors format: Q1.14
 *                  - twiddle2 factors format: Q15
 *                  - Assumptions:
 *                                  1. twiddle1 & twiddle2 - buffers aligned by VLENbytes
 *                                  2. twiddle1 & twiddle2 - buffer size is NP * [4bytes]
 */
void qhdsp_hvx_fft_gen_twiddles_real_ach(int32_t* twiddle1, int32_t* twiddle2, uint32_t NP, uint32_t log2NP)
{
    uint32_t i, k, k1, k2;

    NP     = NP / 2;
    log2NP = log2NP - 1;

    float complex x[NP / 2 + 1];
    float complex y[NP / 4];
    int32_t fixedPointValue;

    float ar, ai;

    // Generate twiddles
    // arrange in bit reversed order

    // 1st stage - calculate float point values
    for (i = 0; i <= NP/2; i++)
    {
        k = bitrev(i, log2NP - 1);
        ar =  qhmath_cos_f((double)(k) * 2.0 * M_PI / (double)NP);
        ai = -qhmath_sin_f((double)(k) * 2.0 * M_PI / (double)NP);
        x[i] = ar + 1i * ai;
    }

    for (i = 0; i < NP / 4; i++)
    {
        k1 = bitrev((2 * i)+1, log2NP - 1);
        k2 = bitrev(i, log2NP - 1);
        k = k1 + k2;
        ar =  qhmath_cos_f((double)(k) * 2.0 * M_PI / (double)NP);
        ai = -qhmath_sin_f((double)(k) * 2.0 * M_PI / (double)NP);
        y[i] = ar + 1i * ai;
    }

    // 2nd stage - convert float point values to 16-bit fixed-point values and pack real&imag parts of twiddle factors into one 32bit word
    for (i = 0; i < NP/4; i++)
    {
        twiddle1[4*i + 0] = 0x00004000;

        fixedPointValue = create_complex(   (int16_t)(__real__(x[2*i+1])*32768.0/2.0), \
                                            (int16_t)(__imag__(x[2*i+1])*32768.0/2.0));
        twiddle1[4*i + 1] = fixedPointValue;

        fixedPointValue = create_complex(   (int16_t)(__real__(x[i])*32768.0/2.0), \
                                            (int16_t)(__imag__(x[i])*32768.0/2.0));
        twiddle1[4*i + 2] = fixedPointValue;

        fixedPointValue = create_complex(   (int16_t)(__real__(y[i])*32768.0/2.0), \
                                            (int16_t)(__imag__(y[i])*32768.0/2.0));
        twiddle1[4*i + 3] = fixedPointValue;
    }

    for (i = 1; i <= NP; i++)
    {
        ar = qhmath_sin_f((double)(i) * M_PI / (double)NP);
        ai = qhmath_cos_f((double)(i) * M_PI / (double)NP);

        fixedPointValue = create_complex(   (ar == (float)1.0)?(int16_t)(0x7fff):(int16_t)(ar*32768.0)   ,  \
                                            (ai == (float)1.0)?(int16_t)(0x7fff):(int16_t)(ai*32768.0)   );

        twiddle2[i - 1] = fixedPointValue;
    }
}

/**
 * @brief           [HVX] Generate twiddle factors for [fixed-point] real 2D FFT/IFFT functions.
 * @param[in,out]   twiddle1 - output buffer for storing generated twiddle factors - for N/2-point complex FFT
 * @param[in,out]   twiddle2 - output buffer for storing generated twiddle factors - for last stage
 * @param[in]       NP - number of points on which FFT/IFFT is performed
 * @param[in]       log2NP - logarithm of power 2 of number of points
 * @note
 *                  - Generated twiddle factors are used for both FFT and IFFT.
 *                  - Code doesn't utilize HVX vector instructions/parallelism.
 *                  - twiddle1 factors format: Q1.14
 *                  - twiddle2 factors format: Q15
 *                  - Assumptions:
 *                                  1. twiddle1 & twiddle2 - buffers aligned by VLENbytes
 *                                  2. twiddle1 - buffer size is NP * [4bytes]
 *                                  2. twiddle2 - buffer size is NP/2 * [4bytes]
 */
void qhdsp_hvx_2D_fft_gen_twiddles_real_ach(int32_t* twiddle1, int32_t* twiddle2, uint32_t NP, uint32_t log2NP)
{
    uint32_t i, k, k1, k2;

    NP     = NP / 2;
    log2NP = log2NP - 1;

    float complex x[NP + 1];
    float complex y[NP / 2];
    int32_t fixedPointValue;

    float ar, ai;

    // Generate twiddles
    // arrange in bit reversed order

    // 1st stage - calculate float point values
    for (i = 0; i <= NP; i++)
    {
        k = bitrev(i, log2NP - 1);
        ar =  qhmath_cos_f((double)(k) * 2.0 * M_PI / (double)NP);
        ai = -qhmath_sin_f((double)(k) * 2.0 * M_PI / (double)NP);
        x[i] = ar + 1i * ai;
    }

    for (i = 0; i < NP / 2; i++)
    {
        k1 = bitrev((2 * i)+1, log2NP - 1);
        k2 = bitrev(i, log2NP - 1);
        k = k1 + k2;
        ar =  qhmath_cos_f((double)(k) * 2.0 * M_PI / (double)NP);
        ai = -qhmath_sin_f((double)(k) * 2.0 * M_PI / (double)NP);
        y[i] = ar + 1i * ai;
    }

    // 2nd stage - convert float point values to 16-bit fixed-point values and pack real&imag parts of twiddle factors into one 32bit word
    for (i = 0; i < NP/2; i++)
    {
        twiddle1[4*i + 0] = 0x00004000;

        fixedPointValue = create_complex(   (int16_t)(__real__(x[2*i+1])*32768.0/2.0), \
                                            (int16_t)(__imag__(x[2*i+1])*32768.0/2.0));
        twiddle1[4*i + 1] = fixedPointValue;

        fixedPointValue = create_complex(   (int16_t)(__real__(x[i])*32768.0/2.0), \
                                            (int16_t)(__imag__(x[i])*32768.0/2.0));
        twiddle1[4*i + 2] = fixedPointValue;

        fixedPointValue = create_complex(   (int16_t)(__real__(y[i])*32768.0/2.0), \
                                            (int16_t)(__imag__(y[i])*32768.0/2.0));
        twiddle1[4*i + 3] = fixedPointValue;
    }

    for (i = 1; i <= NP; i++)
    {
        ar = qhmath_sin_f((double)(i) * M_PI / (double)NP);
        ai = qhmath_cos_f((double)(i) * M_PI / (double)NP);

        fixedPointValue = create_complex(   (ar == (float)1.0)?(int16_t)(0x7fff):(int16_t)(ar*32768.0)   ,  \
                                            (ai == (float)1.0)?(int16_t)(0x7fff):(int16_t)(ai*32768.0)   );

        twiddle2[i - 1] = fixedPointValue;
    }
}

#if __HVX_ARCH__ >= 68

/**
 * @brief           [HVX] Generate twiddle factors for [float-point] complex 1D FFT/IFFT functions.
 * @param[in,out]   twiddle - output buffer for storing generated twiddle factors
 * @param[in]       NP - number of points on which FFT/IFFT is performed
 * @param[in]       log2NP - logarithm of power 2 of number of points
 * @return
 * @note
 *                  - Generated twiddle factors are used for both FFT and IFFT.
 *                  - Code doesn't utilize HVX vector instructions/parallelism.
 *                  - Assumptions:
 *                                  1. twiddle - buffer aligned by VLENbytes
 *                                  2. twiddle buffer size is NP * [8bytes]
 */
void qhdsp_hvx_fft_gen_twiddles_complex_acf(float complex* twiddle, uint32_t NP, uint32_t log2NP)
{
    uint32_t i, k, k1, k2;
    float complex x[NP / 2];
    float complex y[NP / 4];

    float ar, ai;

    // Generate twiddles
    // arrange in bit reversed order

    for (i = 0; i < NP / 2; i++)
    {
        k = bitrev(i, log2NP - 1);
        ar =  qhmath_cos_f((double)(k) * 2.0 * M_PI / (double)NP);
        ai = -qhmath_sin_f((double)(k) * 2.0 * M_PI / (double)NP);
        x[i] = ar + 1i * ai;
    }

    for (i = 0; i < NP / 4; i++)
    {
        k1 = bitrev((2 * i), log2NP - 1);
        k2 = bitrev(i, log2NP - 1);
        k = k1 + k2;
        ar =  qhmath_cos_f((double)(k) * 2.0 * M_PI / (double)NP);
        ai = -qhmath_sin_f((double)(k) * 2.0 * M_PI / (double)NP);
        y[i] = ar + 1i * ai;
    }

    for (i = 0; i < NP / 4; i++)
    {
        twiddle[4 * i + 0] = 1.0;
        twiddle[4 * i + 1] = x[2 * i];
        twiddle[4 * i + 2] = x[i];
        twiddle[4 * i + 3] = y[i];
    }
}

/**
 * @brief           [HVX] Generate twiddle factors for [float-point] real 1D FFT/IFFT functions.
 * @param[in,out]   twiddle1 - output buffer for storing generated twiddle factors - for N/2-point complex FFT
 * @param[in,out]   twiddle2 - output buffer for storing generated twiddle factors - for last stage
 * @param[in]       NP - number of points on which FFT/IFFT is performed
 * @param[in]       log2NP - logarithm of power 2 of number of points
 * @note
 *                  - Generated twiddle factors are used for both FFT and IFFT.
 *                  - Code doesn't utilize HVX vector instructions/parallelism.
 *                  - Assumptions:
 *                                  1. twiddle1 & twiddle2 - buffers aligned by VLENbytes
 *                                  2. twiddle1 & twiddle2 - buffer size is NP * [8bytes]
 */
void qhdsp_hvx_fft_gen_twiddles_real_acf(float complex *twiddle1, float complex *twiddle2, uint32_t np, uint32_t log2np)
{
    uint32_t i, k, k1, k2;
    float ar, ai;

    np     = np / 2;
    log2np = log2np - 1;

    // Generate twiddles for complexFFT
    // arrange in bit reversed order
    for (i = 0; i < np / 4; i++)
    {
        twiddle1[4 * i + 0] = 1.0;

        k2 = bitrev(2 * i, log2np - 1);
        ar =  qhmath_cos_f((double)(k2) * 2.0 * M_PI / (double)np);
        ai = -qhmath_sin_f((double)(k2) * 2.0 * M_PI / (double)np);
        twiddle1[4 * i + 1] = ar + 1i * ai;

        k1 = bitrev(i, log2np - 1);
        ar =  qhmath_cos_f((double)(k1) * 2.0 * M_PI / (double)np);
        ai = -qhmath_sin_f((double)(k1) * 2.0 * M_PI / (double)np);
        twiddle1[4 * i + 2] = ar + 1i * ai;

        k = k1 + k2;
        ar =  qhmath_cos_f((double)(k) * 2.0 * M_PI / (double)np);
        ai = -qhmath_sin_f((double)(k) * 2.0 * M_PI / (double)np);
        twiddle1[4 * i + 3] = ar + 1i * ai;
    }

    for (i = 1; i <= np; i++)
    {
        ar = -0.5 * qhmath_sin_f((double)(i) * M_PI / (double)np);
        ai = -0.5 * qhmath_cos_f((double)(i) * M_PI / (double)np);
        twiddle2[i - 1] = ar + 1i * ai;
    }
}

/**
 * @brief           [HVX] Generate twiddle factors for [float-point] real 2D FFT/IFFT functions.
 * @param[in,out]   twiddle1 - output buffer for storing generated twiddle factors - for N/2-point complex FFT
 * @param[in,out]   twiddle2 - output buffer for storing generated twiddle factors - for last stage
 * @param[in]       NP - number of points on which FFT/IFFT is performed
 * @param[in]       log2NP - logarithm of power 2 of number of points
 * @note
 *                  - Generated twiddle factors are used for both FFT and IFFT.
 *                  - Code doesn't utilize HVX vector instructions/parallelism.
 *                  - Assumptions:
 *                                  1. twiddle1 & twiddle2 - buffers aligned by VLENbytes
 *                                  2. twiddle1 - buffer size is NP * [8bytes]
 *                                  2. twiddle2 - buffer size is NP/2 * [8bytes]
 */
void qhdsp_hvx_2D_fft_gen_twiddles_real_acf(float complex* twiddle1, float complex* twiddle2, uint32_t NP, uint32_t log2NP)
{
    uint32_t i, k, k1, k2;
    float complex x[NP / 2];
    float complex y[NP / 4];

    float ar, ai;

    // Generate twiddles
    // arrange in bit reversed order

    for (i = 0; i < NP / 2; i++)
    {
        k = bitrev(i, log2NP - 1);
        ar =  qhmath_cos_f((double)(k) * 2.0 * M_PI / (double)NP);
        ai = -qhmath_sin_f((double)(k) * 2.0 * M_PI / (double)NP);
        x[i] = ar + 1i * ai;
    }

    for (i = 0; i < NP / 4; i++)
    {
        k1 = bitrev((2 * i), log2NP - 1);
        k2 = bitrev(i, log2NP - 1);
        k = k1 + k2;
        ar =  qhmath_cos_f((double)(k) * 2.0 * M_PI / (double)NP);
        ai = -qhmath_sin_f((double)(k) * 2.0 * M_PI / (double)NP);
        y[i] = ar + 1i * ai;
    }

    for (i = 0; i < NP / 4; i++)
    {
        twiddle1[4 * i + 0] = 1.0;
        twiddle1[4 * i + 1] = x[2 * i];
        twiddle1[4 * i + 2] = x[i];
        twiddle1[4 * i + 3] = y[i];
    }

    NP = NP/2;

    for (i = 1; i <= NP; i++)
    {
        ar = -0.5 * qhmath_sin_f((double)(i) * M_PI / (double)NP);
        ai = -0.5 * qhmath_cos_f((double)(i) * M_PI / (double)NP);
        twiddle2[i - 1] = ar + 1i * ai;
    }
}

/**
 * @brief           [HVX] Generate twiddle factors for [half precision float-point] complex 1D FFT/IFFT functions.
 * @param[in,out]   twiddle - output buffer for storing generated twiddle factors
 * @param[in]       NP - number of points on which FFT/IFFT is performed
 * @param[in]       log2NP - logarithm of power 2 of number of points
 * @return
 * @note
 *                  - Generated twiddle factors are used for both FFT and IFFT.
 *                  - Code doesn't utilize HVX vector instructions/parallelism.
 *                  - Assumptions:
 *                                  1. twiddle - buffer aligned by VLENbytes
 *                                  2. twiddle buffer size is NP * [4bytes]
 */
void qhdsp_hvx_fft_gen_twiddles_complex_achf(qhl_cfloat16_t* twiddle, uint32_t NP, uint32_t log2NP)
{
    uint32_t i, k, k1, k2;
    float complex x[NP / 2];
    float complex y[NP / 4];

    float ar, ai;

    // Generate twiddles
    // arrange in bit reversed order

    for (i = 0; i < NP / 2; i++)
    {
        k = bitrev(i, log2NP - 1);
        ar =  qhmath_cos_f((double)(k) * 2.0 * M_PI / (double)NP);
        ai = -qhmath_sin_f((double)(k) * 2.0 * M_PI / (double)NP);
        x[i] = ar + 1i * ai;
    }

    for (i = 0; i < NP / 4; i++)
    {
        k1 = bitrev((2 * i), log2NP - 1);
        k2 = bitrev(i, log2NP - 1);
        k = k1 + k2;
        ar =  qhmath_cos_f((double)(k) * 2.0 * M_PI / (double)NP);
        ai = -qhmath_sin_f((double)(k) * 2.0 * M_PI / (double)NP);
        y[i] = ar + 1i * ai;
    }

    __fp16 *twiddle_ptr = (__fp16 *)twiddle;

    for (i = 0; i < NP / 4; i++)
    {
        *twiddle_ptr++ = (__fp16)((float)1.0);      // real part
        *twiddle_ptr++ = (__fp16)((float)0.0);      // imag part
        //twiddles[4 * i + 0] = 1.0;

        *twiddle_ptr++ = (__fp16)(qhcomplex_creal_f(x[2 * i]));     // real part
        *twiddle_ptr++ = (__fp16)(qhcomplex_cimag_f(x[2 * i]));     // imag part
        //twiddles[4 * i + 1] = x[2 * i];

        *twiddle_ptr++ = (__fp16)(qhcomplex_creal_f(x[i]));      // real part
        *twiddle_ptr++ = (__fp16)(qhcomplex_cimag_f(x[i]));      // imag part
        //twiddles[4 * i + 2] = x[i];

        *twiddle_ptr++ = (__fp16)(qhcomplex_creal_f(y[i]));     // real part
        *twiddle_ptr++ = (__fp16)(qhcomplex_cimag_f(y[i]));     // imag part
        //twiddles[4 * i + 3] = y[i];
    }
}

/**
 * @brief           [HVX] Generate twiddle factors for [half precision float-point] real 1D FFT/IFFT functions.
 * @param[in,out]   twiddle1 - output buffer for storing generated twiddle factors - for N/2-point complex FFT
 * @param[in,out]   twiddle2 - output buffer for storing generated twiddle factors - for last stage
 * @param[in]       NP - number of points on which FFT/IFFT is performed
 * @param[in]       log2NP - logarithm of power 2 of number of points
 * @note
 *                  - Generated twiddle factors are used for both FFT and IFFT.
 *                  - Code doesn't utilize HVX vector instructions/parallelism.
 *                  - Assumptions:
 *                                  1. twiddle1 & twiddle2 - buffers aligned by VLENbytes
 *                                  2. twiddle1 & twiddle2 - buffer size is NP * [4bytes]
 */
void qhdsp_hvx_fft_gen_twiddles_real_achf(qhl_cfloat16_t *twiddle1, qhl_cfloat16_t *twiddle2, uint32_t np, uint32_t log2np)
{
    uint32_t i, k, k1, k2;
    float ar, ai;

    np     = np / 2;
    log2np = log2np - 1;

    __fp16 *twiddle1_ptr = (__fp16 *)twiddle1;
    __fp16 *twiddle2_ptr = (__fp16 *)twiddle2;

    // Generate twiddles for complexFFT
    // arrange in bit reversed order
    for (i = 0; i < np / 4; i++)
    {
        *twiddle1_ptr++ = (__fp16)((float)1.0);      // real part
        *twiddle1_ptr++ = (__fp16)((float)0.0);      // imag part
        //twiddle1[4 * i + 0] = 1.0;

        k2 = bitrev(2 * i, log2np - 1);
        ar =  qhmath_cos_f((double)(k2) * 2.0 * M_PI / (double)np);
        ai = -qhmath_sin_f((double)(k2) * 2.0 * M_PI / (double)np);

        *twiddle1_ptr++ = (__fp16)ar;     // real part
        *twiddle1_ptr++ = (__fp16)ai;     // imag part
        //twiddle1[4 * i + 1] = ar + 1i * ai;

        k1 = bitrev(i, log2np - 1);
        ar =  qhmath_cos_f((double)(k1) * 2.0 * M_PI / (double)np);
        ai = -qhmath_sin_f((double)(k1) * 2.0 * M_PI / (double)np);

        *twiddle1_ptr++ = (__fp16)ar;     // real part
        *twiddle1_ptr++ = (__fp16)ai;     // imag part
        //twiddle1[4 * i + 2] = ar + 1i * ai;

        k = k1 + k2;
        ar =  qhmath_cos_f((double)(k) * 2.0 * M_PI / (double)np);
        ai = -qhmath_sin_f((double)(k) * 2.0 * M_PI / (double)np);

        *twiddle1_ptr++ = (__fp16)ar;     // real part
        *twiddle1_ptr++ = (__fp16)ai;     // imag part
        //twiddle1[4 * i + 3] = ar + 1i * ai;
    }

    for (i = 1; i <= np; i++)
    {
        ar = -0.5 * qhmath_sin_f((double)(i) * M_PI / (double)np);
        ai = -0.5 * qhmath_cos_f((double)(i) * M_PI / (double)np);

        *twiddle2_ptr++ = (__fp16)ar;     // real part
        *twiddle2_ptr++ = (__fp16)ai;     // imag part
        //twiddle2[i - 1] = ar + 1i * ai;
    }
}

/**
 * @brief           [HVX] Generate twiddle factors for [half precision float-point] real 2D FFT/IFFT functions.
 * @param[in,out]   twiddle1 - output buffer for storing generated twiddle factors - for N/2-point complex FFT
 * @param[in,out]   twiddle2 - output buffer for storing generated twiddle factors - for last stage
 * @param[in]       NP - number of points on which FFT/IFFT is performed
 * @param[in]       log2NP - logarithm of power 2 of number of points
 * @note
 *                  - Generated twiddle factors are used for both FFT and IFFT.
 *                  - Code doesn't utilize HVX vector instructions/parallelism.
 *                  - Assumptions:
 *                                  1. twiddle1 & twiddle2 - buffers aligned by VLENbytes
 *                                  2. twiddle1 - buffer size is NP * [4bytes]
 *                                  2. twiddle2 - buffer size is NP/2 * [4bytes]
 */
void qhdsp_hvx_2D_fft_gen_twiddles_real_achf(qhl_cfloat16_t* twiddle1, qhl_cfloat16_t* twiddle2, uint32_t NP, uint32_t log2NP)
{
    uint32_t i, k, k1, k2;
    float complex x[NP / 2];
    float complex y[NP / 4];

    float ar, ai;

    // Generate twiddles
    // arrange in bit reversed order

    for (i = 0; i < NP / 2; i++)
    {
        k = bitrev(i, log2NP - 1);
        ar =  qhmath_cos_f((double)(k) * 2.0 * M_PI / (double)NP);
        ai = -qhmath_sin_f((double)(k) * 2.0 * M_PI / (double)NP);
        x[i] = ar + 1i * ai;
    }

    for (i = 0; i < NP / 4; i++)
    {
        k1 = bitrev((2 * i), log2NP - 1);
        k2 = bitrev(i, log2NP - 1);
        k = k1 + k2;
        ar =  qhmath_cos_f((double)(k) * 2.0 * M_PI / (double)NP);
        ai = -qhmath_sin_f((double)(k) * 2.0 * M_PI / (double)NP);
        y[i] = ar + 1i * ai;
    }

    __fp16 *twiddle_ptr = (__fp16 *)twiddle1;

    for (i = 0; i < NP / 4; i++)
    {
        *twiddle_ptr++ = (__fp16)((float)1.0);
        *twiddle_ptr++ = (__fp16)((float)0.0);
        //twiddle1[4 * i + 0] = 1.0;

        *twiddle_ptr++ = (__fp16)(qhcomplex_creal_f(x[2 * i]));
        *twiddle_ptr++ = (__fp16)(qhcomplex_cimag_f(x[2 * i]));
        //twiddle1[4 * i + 1] = x[2 * i];

        *twiddle_ptr++ = (__fp16)(qhcomplex_creal_f(x[i]));
        *twiddle_ptr++ = (__fp16)(qhcomplex_cimag_f(x[i]));
        //twiddle1[4 * i + 2] = x[i];

        *twiddle_ptr++ = (__fp16)(qhcomplex_creal_f(y[i]));
        *twiddle_ptr++ = (__fp16)(qhcomplex_cimag_f(y[i]));
        //twiddle1[4 * i + 3] = y[i];
    }

    NP = NP/2;

    twiddle_ptr = (__fp16 *)twiddle2;
    for (i = 1; i <= NP; i++)
    {
        ar = -0.5 * qhmath_sin_f((double)(i) * M_PI / (double)NP);
        ai = -0.5 * qhmath_cos_f((double)(i) * M_PI / (double)NP);

        *twiddle_ptr++ = (__fp16)ar;
        *twiddle_ptr++ = (__fp16)ai;
        //twiddle2[i - 1] = ar + 1i * ai;
    }
}

/**
 * @brief           Computes the real part of the twiddle factor W[n,k] = exp(-2*pi*k/n)
 * @param[in]       k - index of the twiddle factor
 * @param[in]       n - number of points on which FFT is performed
 * @return          cos(2*pi*k/n)
 */
static inline float cosf_k_n(int k, int n)
{
    k = k % n;
    double nf = (double) n;
    double kf = (double) k;
    double theta = (-2.0 * M_PI * kf) / nf;

    double value = qhmath_cos_f(theta);

    if(k == (n>>1)) {
        value = -1.0; //cos(pi)
    }
    if(k == (n>>2)) {
        value =  0.0; //cos(pi/2)
    }
    if(k == (n>>3)) {
        value =  0.70710678118; //cos(pi/4) = 1/sqrt(2)
    }
    if(k == (n>>3)+(n>>2)) {
        value = -0.70710678118; //cos(3*pi/4) = -1/sqrt(2)
    }

    return (float) value;
}

/**
 * @brief           Computes the imaginary part of the twiddle factor W[n,k] = exp(-2*pi*k/n)
 * @param[in]       k - index of the twiddle factor
 * @param[in]       n - number of points on which FFT is performed
 *
 * @return          -sin(2*pi*k/n)
 */
static inline float sinf_k_n(int k, int n)
{
    k = k % n;
    double nf = (double) n;
    double kf = (double) k;
    double theta = (-2.0 * M_PI * kf) / nf;

    double value = qhmath_sin_f(theta);

    if(k == (n>>1))
        value = 0.0; //-sin(pi)

    if(k == (n>>2))
        value = -1.0; //-sin(pi/2)

    if(k == (n>>3))
        value = -0.70710678118; //-sin(pi/4) = -1/sqrt(2)

    if(k == (n>>3)+(n>>2))
        value = -0.70710678118; //-sin(3*pi/4) = -1/sqrt(2)

    return (float) value;
}

/**
 * @brief           Deals the elements of in_buf into the upper and lower halves of out_buf.
 *                  Even elements are placed in the lower half, odd elements in the upper half.
 * @param[out]      out_buf - output buffer
 * @param[in]       in_buf  - input buffer
 * @param[in]       n - number of points on which FFT is performed
 */
static inline void deal_buf_odd_even(float * out_buf, float *in_buf, int n)
{
    for(int i=0; i<n/2; i++) {
        out_buf[i]     = in_buf[2*i];
        out_buf[i+n/2] = in_buf[2*i+1];
    }

    return;
}

/**
 * @brief           Generates twiddle factors from the bit-reversed table vec_tw for the 1st threee stages
 *
 * @param[out]      tw - twiddle factor table for the 1st three FFT stages
 * @param[in]       vec_tw - vector table of twiddle factors stored in bit-reversed order
 * @param[in]       n - number of points on which FFT is performed
 * @note
 *                  - Generated twiddle factors are in qfloat32 format
 *
 */
static void initial_twiddles_acqf32(unsigned int * tw, unsigned int * vec_tw, int n)
{

        if (n==64)
        {
                int k_1[4] = {0,4,8,12};
                int k_2[4] = {0,8,16,24};
                int k_3[4] = {0,12,24,36};

                uint32_float_type u32_sf_r, u32_sf_i;
                for(int i=0; i<4; i++)
                {
                        int k1 = k_1[i];
                        int k2 = k_2[i];
                        int k3 = k_3[i];

                        double theta1 = (-2.0 * M_PI * k1) / n;
                        double theta2 = (-2.0 * M_PI * k2) / n;
                        double theta3 = (-2.0 * M_PI * k3) / n;

                        u32_sf_r.fp = qhmath_cos_f(theta2);
                        u32_sf_i.fp = qhmath_sin_f(theta2);

                        tw[i] = u32_sf_r.uw;
                        tw[i+4] = u32_sf_r.uw;
                        tw[i+8] = u32_sf_r.uw;
                        tw[i+12] = u32_sf_r.uw;

                        tw[i+16] = u32_sf_i.uw;
                        tw[i+20] = u32_sf_i.uw;
                        tw[i+24] = u32_sf_i.uw;
                        tw[i+28] = u32_sf_i.uw;

                        u32_sf_r.fp = qhmath_cos_f(theta1);
                        u32_sf_i.fp = qhmath_sin_f(theta1);

                        tw[i+32] = u32_sf_r.uw;
                        tw[i+36] = u32_sf_r.uw;
                        tw[i+40] = u32_sf_r.uw;
                        tw[i+44] = u32_sf_r.uw;

                        tw[i+48] = u32_sf_i.uw;
                        tw[i+52] = u32_sf_i.uw;
                        tw[i+56] = u32_sf_i.uw;
                        tw[i+60] = u32_sf_i.uw;

                        u32_sf_r.fp = qhmath_cos_f(theta3);
                        u32_sf_i.fp = qhmath_sin_f(theta3);

                        tw[i+64] = u32_sf_r.uw;
                        tw[i+68] = u32_sf_r.uw;
                        tw[i+72] = u32_sf_r.uw;
                        tw[i+76] = u32_sf_r.uw;

                        tw[i+80] = u32_sf_i.uw;
                        tw[i+84] = u32_sf_i.uw;
                        tw[i+88] = u32_sf_i.uw;
                        tw[i+92] = u32_sf_i.uw;

                }

                HVX_Vector vzero = Q6_V_vzero();
                HVX_Vector Vec1 = Q6_Vqf32_vadd_VsfVsf(*(HVX_Vector *)&tw[0], vzero); //wr2
                HVX_Vector Vec2 = Q6_Vqf32_vadd_VsfVsf(*(HVX_Vector *)&tw[32], vzero); //wr2
                HVX_Vector Vec3 = Q6_Vqf32_vadd_VsfVsf(*(HVX_Vector *)&tw[64], vzero); //wr2
                *(HVX_Vector *) &tw[0] = Vec1;
                *(HVX_Vector *) &tw[32] = Vec2;
                *(HVX_Vector *) &tw[64] = Vec3;

                //Twiddle factor values in qfloat32 format stored in bit-reversed order
                for(int i=0; i < 3*n/2; i++) 
                {
                    tw[i+3*n/2] = vec_tw[i];
                }
        }
        else
        {
                int NUM_ELEMS = 128/sizeof(unsigned int);

                //copy the splat table into the first 256 bytes of the packed twiddle factor table
                for(int i=0; i<2*NUM_ELEMS; i++) {
                    tw[i] = *(unsigned int *) &splat_table_complex_sf[4*i];
                }

                //Twiddle factor values in qfloat32 format stored in bit-reversed order
                for(int i=0; i < 3*n/2; i++) {
                    tw[i+64] = vec_tw[i];
                }
        }



    return;
}

/**
 * @brief
 *
 * @param[out]      tw - twiddle factors that are used in later FFT stages (> 3)
 * @param[in]       vec_tw  - vector table of twiddle factors stored in bit-reversed order
 * @param[in]       n - number of points on which FFT is performed
 * @note
 *                  - Generated twiddle factors are in qfloat32 format
 *
 */
static void final_twiddles_acqf32(unsigned int *tw, unsigned int *vec_tw, int n)
{
    int NUM_ELEMS = 32;
    int k = 0;
    int fft_step = n/(8*NUM_ELEMS);
    int scale = 4;
    int base = 0;

    for(int i=0; i < fft_step; i++) {
        for(int j=0; j < 6; j++) {
            tw[6*i+j] = vec_tw[k + j*NUM_ELEMS] ;
        }
        k += 12*NUM_ELEMS;
    }

    base = 6*fft_step;
    fft_step >>= 2;
    while(fft_step > 1) {
        for(int i=0; i < fft_step; i++) {
            for(int j=0; j < 6; j++) {
                tw[base + 6*i + j] = tw[6*scale*i + j];
            }
        }
        scale = scale * 4;
        base += 6*fft_step;
        fft_step >>= 2;
    }

    return;
}

/**
 * @brief           Creates a table of twiddle factors in bit-reversed order and stores them in qfloat32 format
 *
 * @param[out]      twiddles - twiddle factor buffer
 * @param[in]       n - number of points on which FFT is performed
 * @note
 *                  - Generated twiddle factors are in qfloat32 format
 */
void qhdsp_hvx_fft_gen_twiddles_complex_acqf32(unsigned int *twiddles, int n)
{

    unsigned int __attribute__((aligned(128))) vec_tw[2*n];  // vector table of twiddle factors stored in bit-reversed order
    float        __attribute__((aligned(128))) scratch_buf[3*n]; // scratch buffer to compute vec_tw

    float *w_real_1 = &scratch_buf[(3*n)*0/6]; //real(W[1*k,n])
    float *w_real_2 = &scratch_buf[(3*n)*1/6]; //imag(W[1*k,n])
    float *w_real_3 = &scratch_buf[(3*n)*2/6]; //real(W[2*k,n])
    float *w_imag_1 = &scratch_buf[(3*n)*3/6]; //imag(W[2*k,n])
    float *w_imag_2 = &scratch_buf[(3*n)*4/6]; //real(W[3*k,n])
    float *w_imag_3 = &scratch_buf[(3*n)*5/6]; //imag(W[3*k,n])

    for(int i=0; i<n/2; i++) {
        int k1 = i & 0xFFFFFFFF;
        // W[0,n], W[1,n], W[2,n], W[3,n], ..., W[n/2-2,n], W[n/2-1,n]
        w_real_1[i] = cosf_k_n(k1, n);
        w_imag_1[i] = sinf_k_n(k1, n);

        //temporarily store the results in w_real_3, w_imag_3 before dealing them to w_real_2, w_imag_2
        // W[0,n], W[0,n], W[2,n], W[2,n] ..., W[n/2-2,n], W[n/2-2,n]
        int k2 = i & ~(1);
        w_real_3[i] = cosf_k_n(k2, n);
        w_imag_3[i] = sinf_k_n(k2, n);
    }

    //calculate w_real_2 and w_imag_2 by dealing the temp values in w_real_3 and w_imag_3
    deal_buf_odd_even(w_real_2, w_real_3, n/2); // Wr[0,n], Wr[2,n], Wr[4,n], ..., Wr[n/4-2,n], Wr[0,n], Wr[2,n], Wr[4,n], ..., Wr[n/4-2,n]
    deal_buf_odd_even(w_imag_2, w_imag_3, n/2); // Wi[0,n], Wi[2,n], Wi[4,n], ..., Wi[n/4-2,n], Wi[0,n], Wi[2,n], Wi[4,n], ..., Wi[n/4-2,n]

    for(int i=0; i<n/4; i++) {
        int k3 = 3*(i & 0xFFFFFFFF);
        // W[0,n], W[3,n], W[6,n], W[3,n], ..., W[n/4-2,n], W[n/4-1,n]
        w_real_3[i] = cosf_k_n(k3, n);
        w_imag_3[i] = sinf_k_n(k3, n);
    }

    int NUM_ELEMS = (n == 64) ? 16 : 128/sizeof(unsigned int); //number of 32-bit elements per HVX Vector
    int num_iters = n/sizeof(unsigned int);

    uint32_float_type u32_sf[6];

    for(int i=0; i<num_iters; i+=NUM_ELEMS) {
        // store the twiddles in bit-reversed order 0, 1, 2, 3 -> 0, 2, 1, 3
        // omit index zero because W[0*k, n] = 1 + 0.0*j
        for(int j=0; j<NUM_ELEMS; j++) {
            u32_sf[0].fp = w_real_2[i+j];
            u32_sf[1].fp = w_imag_2[i+j];
            u32_sf[2].fp = w_real_1[i+j];
            u32_sf[3].fp = w_imag_1[i+j];
            u32_sf[4].fp = w_real_3[i+j];
            u32_sf[5].fp = w_imag_3[i+j];

            vec_tw[6*i + j + 0*NUM_ELEMS] = u32_sf[0].uw; //wr2
            vec_tw[6*i + j + 1*NUM_ELEMS] = u32_sf[1].uw; //wi2
            vec_tw[6*i + j + 2*NUM_ELEMS] = u32_sf[2].uw; //wr1
            vec_tw[6*i + j + 3*NUM_ELEMS] = u32_sf[3].uw; //wi1
            vec_tw[6*i + j + 4*NUM_ELEMS] = u32_sf[4].uw; //wr3
            vec_tw[6*i + j + 5*NUM_ELEMS] = u32_sf[5].uw; //wi3
        }

        // Convert the twiddle factors into qfloat32 format
        HVX_Vector vzero = Q6_V_vzero();
        HVX_Vector v_tw_r1 = Q6_Vqf32_vadd_VsfVsf(*(HVX_Vector *)&vec_tw[6*i + 0*NUM_ELEMS], vzero); //wr2
        HVX_Vector v_tw_i1 = Q6_Vqf32_vadd_VsfVsf(*(HVX_Vector *)&vec_tw[6*i + 1*NUM_ELEMS], vzero); //wi2
        HVX_Vector v_tw_r2 = Q6_Vqf32_vadd_VsfVsf(*(HVX_Vector *)&vec_tw[6*i + 2*NUM_ELEMS], vzero); //wr1
        HVX_Vector v_tw_i2 = Q6_Vqf32_vadd_VsfVsf(*(HVX_Vector *)&vec_tw[6*i + 3*NUM_ELEMS], vzero); //wi1
        HVX_Vector v_tw_r3 = Q6_Vqf32_vadd_VsfVsf(*(HVX_Vector *)&vec_tw[6*i + 4*NUM_ELEMS], vzero); //wr3
        HVX_Vector v_tw_i3 = Q6_Vqf32_vadd_VsfVsf(*(HVX_Vector *)&vec_tw[6*i + 5*NUM_ELEMS], vzero); //wi3

        //Store the output in qfloat32 format
        *(HVX_Vector *) &vec_tw[6*i + 0*NUM_ELEMS] = v_tw_r1; //wr2;
        *(HVX_Vector *) &vec_tw[6*i + 1*NUM_ELEMS] = v_tw_i1; //wi2;
        *(HVX_Vector *) &vec_tw[6*i + 2*NUM_ELEMS] = v_tw_r2; //wr1;
        *(HVX_Vector *) &vec_tw[6*i + 3*NUM_ELEMS] = v_tw_i2; //wi1;
        *(HVX_Vector *) &vec_tw[6*i + 4*NUM_ELEMS] = v_tw_r3; //wr3;
        *(HVX_Vector *) &vec_tw[6*i + 5*NUM_ELEMS] = v_tw_i3; //wi3;
    }

    //generate twiddles for 1st three stages
    initial_twiddles_acqf32(twiddles, vec_tw, n);

    //generate twiddles for later FFT stages
    final_twiddles_acqf32((twiddles+3*n), vec_tw, n);

    return;
}

#endif
