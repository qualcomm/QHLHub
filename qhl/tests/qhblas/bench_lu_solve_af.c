/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_lu_solve_af.c

@brief
    Benchmark for measuring performance of qhblas_hvx_lu_solve_af function.

    Benchmark measures number of cycles needed for executing qhblas_hvx_lu_solve_af
    function certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and cycles per member (CPM) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls
    CPM = CPC / n

=============================================================================**/

#if __HEXAGON_ARCH__ >= 68

#include <stdio.h>
#include <stdlib.h>
#include "qhl_common.h"
#include "qhmath.h"
#if (RUN_ON_HVX == 1)
    #include "qhblas_hvx.h"
#endif

#define N 64

static float input_mtx[N * N];
static float input_vec[N];
static float output_vec[N];
static float lu_scratch[N * N];
static int32_t piv_scratch[N];

static int32_t qhl_lu_solve_af(float *restrict input_matrix, float *restrict input_vector,
                                float *restrict output_vector, float *restrict lu_scr,
                                int32_t *restrict piv_scr, uint32_t n)
{
    #if (RUN_ON_HVX == 1)
        return qhblas_hvx_lu_solve_af(input_matrix, input_vector, output_vector, lu_scr, piv_scr, n);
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

    for (uint32_t i = 0; i < N; ++i)
    {
        for (uint32_t j = 0; j < N; ++j)
            input_mtx[i * N + j] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
        input_mtx[i * N + i] += 100.0f;
        input_vec[i] = (float)((i * 3) % 50) - 25.0f;
    }

    performance_high();
    printf("Benchmark for qhl_lu_solve_af function:\n");

    double cpc = 0.0;
    double uspc = 0.0;
    for (uint32_t j = 0; j < NR_OF_ITERATIONS; ++j)
    {
        measurement_start();
        qhl_lu_solve_af(input_mtx, input_vec, output_vec, lu_scratch, piv_scratch, N);
        measurement_finish();
        cpc += measurement_get_cycles();
        uspc += measurement_get_us();
    }
    cpc /= (double)NR_OF_ITERATIONS;
    uspc /= (double)NR_OF_ITERATIONS;
    double cpm = cpc / (double)N;
    double uspm = uspc / (double)N;
    printf("  %11.4f CPC %11.4f MPS |  %11.4f CPM  %11.4f MPSpm | n = %lu\n",
           cpc, 1.0 / uspc, cpm, 1.0 / uspm, (unsigned long)N);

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
