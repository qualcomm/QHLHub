/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_matmul_transpose_af.c

@brief
    Benchmark for measuring performance of qhblas_hvx_matmul_transpose_af function.

    Benchmark measures number of cycles needed for executing qhblas_hvx_matmul_transpose_af function
    certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and cycles per member (CPM) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls
    CPM = CPC / (height_of_output_mtx * width_of_output_mtx)

=============================================================================**/

#if __HEXAGON_ARCH__ >= 68

#include <stdio.h>
#include <stdlib.h>
#include "qhl_common.h"
#include "qhmath.h"
#include <string.h>
#include "qhl_woker_pool_frame.h"
#if (RUN_ON_HVX == 1)
    #include "qhblas_hvx.h"
#endif

#define M 16
#define N 100
#define P 140




#if (RUN_ON_HVX == 1)
static float input_mtx1[M * N];
static float input_mtx2[P * N];

static intptr_t qhl_matmul_transpose_adapter(
    void *input1, void *input2, void *output, size_t size, void *params)
{
    // size parameter is ignored for matrix operations
    (void)size;
    (void)params;
    // M, N, P are captured from outer scope
    return (intptr_t)qhblas_hvx_matmul_transpose_af(
        (float *)input1, (float *)input2, (float *)output, M, N, P);
}
#endif


// static int32_t qhl_matmul_transpose_af(float *restrict input_matrix1, float *restrict input_matrix2,
//                                         float *restrict output, uint32_t m, uint32_t n, uint32_t p)
// {
//     #if (RUN_ON_HVX == 1)
//         return qhblas_hvx_matmul_transpose_af(input_matrix1, input_matrix2, output, m, n, p);
//     #else
//         return 0;
//     #endif
// }

int main(int argc, char const *argv[])
{
    #if(RUN_ON_HVX != 1)
        printf("Not supported for scalar\n");
        return 0;
    #else
    uint32_t requested_threads = 1;
    for (int i = 1; i < argc; i++) {
        if (strncmp(argv[i], "threads=", 8) == 0) {
            requested_threads = atoi(argv[i] + 8);
            FARF(HIGH, "Requested threads: %u", requested_threads);
            break;
        }
    }
    qhl_wp_set_num_threads(requested_threads);
    FARF(HIGH,"Benchmark for qhblas_hvx_matmul_transpose_af function:\n");
    FARF(HIGH, "Matrix dimensions: M=%d, N=%d, P=%d\n", M, N, P);
    FARF(HIGH, "Requested threads: %u\n\n", requested_threads);

    qhl_cache_hint_t cache_hint = {
        .input1_multiplier = M * N,      // input_matrix1 size
        .input2_multiplier = P * N,      // input_matrix2 size
        .input2_variable_factor = 0      // Not used
    };

    for (uint32_t i = 0; i < M * N; ++i)
        input_mtx1[i] = (float)rand() / (float)RAND_MAX;
    for (uint32_t i = 0; i < P * N; ++i)
        input_mtx2[i] = (float)rand() / (float)RAND_MAX;
    
    
    QHL_WP_RUN_BINARY_SINGLE_SIZE( qhl_matmul_transpose_adapter, input_mtx1, input_mtx2,
        M * P,                    // Output size
        float, float, float,      // Data types
        &cache_hint               // Parameters
    );
    return 0;
    #endif
}

#else /* __HEXAGON_ARCH__ >= 68 */
#include <stdio.h>
int main()
{
    printf("HVX float is not supported for this architecture.\n");
    return 0;
}
#endif /* __HEXAGON_ARCH__ >= 68 */
