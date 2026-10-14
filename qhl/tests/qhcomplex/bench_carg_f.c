/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_carg_f.c

@brief
    Benchmark of qhcomplex_carg_f function.

=============================================================================**/

#include <stdio.h>
#include <stdlib.h>

#include "qhl_common.h"
#if (RUN_ON_HVX != 1)
    #include "qhcomplex.h"
#else
    #define complex _Complex /**< complex type */
    #define _Complex_I (0.0f+1.0fi) /**< the complex unit i */
    #define I _Complex_I /**< the complex or imaginary unit i */
#endif

#define ARR_LEN         1024
#define NR_ITERATIONS   10000
#define VEC_LEN         10
#define VEC_MAX_ARR_LEN  1024

typedef struct
{
    float lo;  // Lowest value
    float hi;  // Highest value
} range;

range ranges_real[] = {
    {  1.71,  3.14 },
    { -1.71,  1.71 },
    { -1.71, -3.14 }
};

range ranges_imag[] = {
    { -10000.0, 0.0     },
    { -1.0,     1.0     },
    {  0.0 ,    10000.0 }
};

#define RANGE_CNT (sizeof(ranges_real) / sizeof(*ranges_real))

static float complex a[ARR_LEN];
static float r[ARR_LEN];

static float qhl_carg_f(float complex z)
{
    #if (RUN_ON_HVX == 1)
        return 0;
    #else
        return qhcomplex_carg_f(z);
    #endif
}

int main(int argc, char const *argv[])
{
    #if (RUN_ON_HVX == 1)
        printf("Not supported for vector\n");
        return 0;
    #endif

    performance_high();

    // initialize array contents
    for (int i = 0; i < ARR_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_CNT;
        float real_lo = ranges_real[range_index].lo;
        float real_hi = ranges_real[range_index].hi;
        float imag_lo = ranges_imag[range_index].lo;
        float imag_hi = ranges_imag[range_index].hi;

        // Generate random complex number in range
        float real = real_lo + (real_hi - real_lo) * ((float)rand() / (float)RAND_MAX);
        float imag = imag_lo + (imag_hi - imag_lo) * ((float)rand() / (float)RAND_MAX);
        a[i] = _F_COMPLEX_(real, imag);
    }

    // warm-up
    for (int j = 0; j < ARR_LEN; ++j)
        r[j] = qhl_carg_f(a[j]);

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        for (int j = 0; j < ARR_LEN; ++j)
            r[j] = qhl_carg_f(a[j]);
    }
    measurement_finish();
    measurement_print_f("qhcomplex_carg_f", NR_ITERATIONS, ARR_LEN);

    performance_normal();

    return 0;
}
