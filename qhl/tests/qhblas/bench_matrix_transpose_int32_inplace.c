/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_matrix_transpose_int32_inplace.c

@brief
    Benchmark for measuring performance of qhblas_hvx_matrix_transpose_int32_inplace
    function.

    Benchmark measures number of cycles needed for executing the function
    certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and cycles per member (CPM) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls
    CPM = CPC / (height_of_mtx * width_of_mtx)

=============================================================================**/

#if __HEXAGON_ARCH__ >= 68

#include <stdio.h>
#include <stdlib.h>
#include "qhl_common.h"
#include "qhl_woker_pool_frame.h"
#include <string.h>
#include "qhmath.h"
#if (RUN_ON_HVX == 1)
    #include "qhblas_hvx.h"
#endif

#define N 256

#if(RUN_ON_HVX == 1)
static int32_t inplace_mtx[N * N];
static intptr_t qhl_matrix_transpose_int32_inplace_adapter(
    void *input, void *output, size_t size, void *params)
{
    (void)size;    // Suppress unused parameter warning
    (void)params;  // Parameters not needed for this operation
    
    memcpy(output, input, N * N * sizeof(int32_t));
    
    return (intptr_t)qhblas_hvx_matrix_transpose_int32_inplace(
        (int32_t *)output,
        N);
}
#endif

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

    for (uint32_t i = 0; i < N * N; ++i)
        inplace_mtx[i] = (int32_t)rand();

    FARF(HIGH, "Benchmark for qhblas_hvx_matrix_transpose_int32_inplace function:\n");
    FARF(HIGH, "Matrix dimensions: N=%d\n", N);
    FARF(HIGH, "Requested threads: %u\n\n", requested_threads);

    QHL_WP_RUN_UNARY_SINGLE_SIZE(
        qhl_matrix_transpose_int32_inplace_adapter,
        inplace_mtx,
        N * N,                                    // Input size
        int32_t, int32_t,                         // Input and output data types
        NULL                                      // Parameters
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
