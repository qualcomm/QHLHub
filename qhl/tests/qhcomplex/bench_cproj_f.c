/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_cproj_f.c

@brief
    Benchmark of qhcomplex_cproj_f function.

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

#define MAX_FLT __FLT_MAX__
#define INFINITY  __builtin_inff()

typedef struct
{
    float lo; // Lowest value
    float hi; // Highest value
} range;

range ranges[] = {
    { -INFINITY,  0.0f    },
    {  INFINITY,  0.0f    },
    { -MAX_FLT,  -0.0f    },
    {  0.0f,      MAX_FLT }
};

#define RANGE_CNT (sizeof(ranges) / sizeof(*ranges))

static float complex a[ARR_LEN];
static float complex r[ARR_LEN];

static float complex qhl_cproj_f(float complex z)
{
    #if (RUN_ON_HVX == 1)
        return 0;
    #else
        return qhcomplex_cproj_f(z);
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
        size_t range_index = i % RANGE_CNT;
        float lo = ranges[range_index].lo;
        float hi = ranges[range_index].hi;

        // Generate random complex number in range
        float real = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
        float imag = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
        a[i] = _F_COMPLEX_(real, imag);
    }

    // warm-up
    for (int j = 0; j < ARR_LEN; ++j)
        r[j] = qhl_cproj_f(a[j]);

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        for (int j = 0; j < ARR_LEN; ++j)
            r[j] = qhl_cproj_f(a[j]);
    }
    measurement_finish();
    measurement_print_f("qhcomplex_cproj_f", NR_ITERATIONS, ARR_LEN);

    performance_normal();

    return 0;
}
