/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_csin_acf.c

@brief
    Benchmark for measuring performance of qhcomplex_hvx_csin_acf (vector) and
    qhcomplex_csin_acf (scalar) function.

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
#else
    #include "qhcomplex.h"
#endif

#define ARR_LEN       1024

/* Small-angle domain: |real| < 1, |imag| < 0.5, matching the source kernel's
   documented accuracy restriction. */
static range_float_t ranges0[] = {
    { -0.9f, 0.9f }
};

static range_float_t ranges1[] = {
    { -0.45f, 0.45f }
};

#if RUN_ON_HVX == 1
static float complex input[ARR_LEN] __attribute__((aligned(128)));
#else
static float complex input[ARR_LEN];
#endif

static intptr_t qhl_csin_adapter(
    void *input_ptr, void *output_ptr, size_t size, void *params)
{
    // size parameter is the array length
    (void)params;  // Not used
    
    #if RUN_ON_HVX == 1
        return (intptr_t)qhcomplex_hvx_csin_acf(
            (float complex *)input_ptr,
            (float complex *)output_ptr,
            (uint32_t)size);
    #else
        return (intptr_t)qhcomplex_csin_acf(
            (float complex *)input_ptr,
            (float complex *)output_ptr,
            (uint32_t)size);
    #endif
}

int main(int argc, char const *argv[])
{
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
        float real = ranges0[0].lo + (ranges0[0].hi - ranges0[0].lo) * ((float)rand() / (float)RAND_MAX);
        float imag = ranges1[0].lo + (ranges1[0].hi - ranges1[0].lo) * ((float)rand() / (float)RAND_MAX);
        input[i] = _F_COMPLEX_(real, imag);
    }

    #if RUN_ON_HVX == 1
        FARF(HIGH, "Benchmark: qhcomplex_hvx_csin_acf (arr_len=%d)\n", ARR_LEN);
    #else
        FARF(HIGH, "Benchmark: qhcomplex_csin_acf (arr_len=%d)\n", ARR_LEN);
    #endif
    FARF(HIGH, "Requested threads: %u\n");
    FARF(HIGH, "Domain: |real| < 1, |imag| < 0.5\n\n", requested_threads);

    QHL_WP_RUN_UNARY_SINGLE_SIZE(
        qhl_csin_adapter,
        input,
        ARR_LEN,                         // Array size
        float complex, float complex,    // Input and output data types
        NULL
    );

    return 0;
}
