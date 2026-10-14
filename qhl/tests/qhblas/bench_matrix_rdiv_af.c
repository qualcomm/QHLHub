/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_matrix_rdiv_af.c

@brief
    Benchmark for measuring performance of qhblas_hvx_matrix_rdiv_af function.

    Benchmark measures number of cycles needed for executing qhblas_hvx_matrix_rdiv_af
    function certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and cycles per member (CPM) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls
    CPM = CPC / (m * n)

=============================================================================**/

#if __HEXAGON_ARCH__ >= 68

#include <stdio.h>
#include <stdlib.h>
#include "qhl_common.h"
#include "qhmath.h"
#if (RUN_ON_HVX == 1)
    #include "qhblas_hvx.h"
#endif

#define M 8
#define N 64

static float input_a[M * N];
static float input_b[N * N];
static float output_mtx[M * N];
static float scratch[2 * N * N + 4 * N];
static int32_t piv_scratch[N];

static int32_t qhl_matrix_rdiv_af(float *restrict input_matrix_a, float *restrict input_matrix_b,
                                   float *restrict output_matrix, float *restrict scr,
                                   int32_t *restrict piv_scr, uint32_t m, uint32_t n)
{
    #if (RUN_ON_HVX == 1)
        return qhblas_hvx_matrix_rdiv_af(input_matrix_a, input_matrix_b, output_matrix, scr, piv_scr, m, n);
    #else
        return 0;
    #endif
}

int main(void)
{
    #if(RUN_ON_HVX != 1)
        printf("Not supported for scalar\n");
        return 0;
    #endif

    for (uint32_t i = 0; i < M * N; ++i)
        input_a[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
    for (uint32_t i = 0; i < N; ++i)
    {
        for (uint32_t j = 0; j < N; ++j)
            input_b[i * N + j] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
        input_b[i * N + i] += 100.0f;
    }

    performance_high();
    printf("Benchmark for qhl_matrix_rdiv_af function:\n");

    double cpc = 0.0;
    double uspc = 0.0;
    for (uint32_t j = 0; j < NR_OF_ITERATIONS; ++j)
    {
        measurement_start();
        qhl_matrix_rdiv_af(input_a, input_b, output_mtx, scratch, piv_scratch, M, N);
        measurement_finish();
        cpc += measurement_get_cycles();
        uspc += measurement_get_us();
    }
    cpc /= (double)NR_OF_ITERATIONS;
    uspc /= (double)NR_OF_ITERATIONS;
    double cpm = cpc / (double)(M * N);
    double uspm = uspc / (double)(M * N);
    printf("  %11.4f CPC %11.4f MPS |  %11.4f CPM  %11.4f MPSpm | m=%lu n=%lu\n",
           cpc, 1.0 / uspc, cpm, 1.0 / uspm, (unsigned long)M, (unsigned long)N);

    performance_normal();
    return 0;
}

#else /* __HEXAGON_ARCH__ >= 68 */
#include <stdio.h>
int main()
{
    printf("HVX float is not supported for this architecture.\n");
    return 0;
}
#endif /* __HEXAGON_ARCH__ >= 68 */
