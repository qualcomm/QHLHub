/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_conj_acf.c

@brief
    Benchmark for measuring performance of qhcomplex_hvx_conj_acf (vector)
    function.

    Benchmark measures number of cycles needed for executing the function
    certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "qhl_woker_pool_frame.h"
#include "qhl_common.h"
#if RUN_ON_HVX == 1
    #include "qhcomplex_hvx.h"
#endif

#define ARR_LEN       1024

#if RUN_ON_HVX == 1
static float complex input[ARR_LEN] __attribute__((aligned(128)));
static intptr_t qhl_conj_adapter( void *input_ptr, void *output_ptr, size_t size, void *params)
{
    // size parameter is the array length
    (void)params;  // Not used
    
    return (intptr_t)qhcomplex_hvx_conj_acf(
        (float complex *)input_ptr,
        (float complex *)output_ptr,
        (uint32_t)size);
}
#endif

int main(int argc, char const *argv[])
{
#if RUN_ON_HVX != 1
    printf("No scalar kernel supported for qhl_conj_acf\n");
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
    for (uint32_t i = 0; i < ARR_LEN; ++i)
    {
        float real = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
        float imag = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
        input[i] = _F_COMPLEX_(real, imag);
    }
    printf("Benchmark: qhcomplex_hvx_conj_acf (arr_len=%d)\n", ARR_LEN);
    printf("Requested threads: %u\n\n", requested_threads);
    QHL_WP_RUN_UNARY_SINGLE_SIZE(
        qhl_conj_adapter,
        input,
        ARR_LEN,                                  // Array size
        float complex, float complex,             // Input and output data types
        NULL                               // Parameters
    );
    return 0;
#endif
}
