/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_hermitian_transpose_acf.c

@brief
    Benchmark for measuring performance of qhblas_hvx_hermitian_transpose_acf
    (vector) function.

    Benchmark measures number of cycles needed for executing the function
    certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "qhl_common.h"
#if RUN_ON_HVX == 1
    #include "qhblas_hvx.h"
#endif

#define M 18
#define N 20
#define NR_ITERATIONS 10000

#if RUN_ON_HVX == 1
static float complex input_mtx[M * N] __attribute__((aligned(128)));
static float complex output_mtx[N * M] __attribute__((aligned(128)));
#endif

int main(void)
{
#if RUN_ON_HVX != 1
    printf("No scalar kernel supported for qhl_hermitian_transpose_acf\n");
    return 0;
#else
    for (uint32_t i = 0; i < M * N; ++i)
    {
        float real = -10.0f + 20.0f * ((float)rand() / (float)RAND_MAX);
        float imag = -10.0f + 20.0f * ((float)rand() / (float)RAND_MAX);
        input_mtx[i] = _F_COMPLEX_(real, imag);
    }

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        qhblas_hvx_hermitian_transpose_acf(input_mtx, output_mtx, M, N);
    }
    measurement_finish();
    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)(M * N);
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)(M * N);
    printf("Benchmark: qhblas_hvx_hermitian_transpose_acf (m=%d, n=%d, iterations=%d)\n", M, N, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
#endif
}
