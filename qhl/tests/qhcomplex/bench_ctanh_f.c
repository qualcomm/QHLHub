/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_ctanh_f.c

@brief
    Benchmark of qhcomplex_ctanh_f function.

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
    float lo; // Lowest range
    float hi; // Highest range
} range;

range real_ranges[] = {
    { -10.0f, 10.0f  },
    { -10.0f, 10.0f  },
    { -10.0f, 10.0f  },
    { -10.0f, 10.0f  },
    {  11.0f, 88.0f  },
    {  88.0f, 192.0f }
};

range imag_ranges[] = {
    { -0.001f, 0.001f  },
    {  0.001f, 10.0f   },
    {  10.0f,  100.0f  },
    {  100.0f, 1000.0f },
    {  10.0f,  100.0f  },
    {  100.0f, 1000.0f }
};

#define RANGE_CNT (sizeof(real_ranges) / sizeof(*real_ranges))

static float complex a[ARR_LEN];
static float complex r[ARR_LEN];

static float complex qhl_ctanh_f(float complex z)
{
    #if (RUN_ON_HVX == 1)
        return 0;
    #else
        return qhcomplex_ctanh_f(z);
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
        float real_lo = real_ranges[range_index].lo;
        float real_hi = real_ranges[range_index].hi;
        float imag_lo = imag_ranges[range_index].lo;
        float imag_hi = imag_ranges[range_index].hi;

        float real = real_lo + (real_hi - real_lo) * ((float)rand() / (float)RAND_MAX);
        float imag = imag_lo + (imag_hi - imag_lo) * ((float)rand() / (float)RAND_MAX);
        a[i] = _F_COMPLEX_(real, imag);
    }

    // warm-up
    for (int j = 0; j < ARR_LEN; ++j)
        r[j] = qhl_ctanh_f(a[j]);

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        for (int j = 0; j < ARR_LEN; ++j)
            r[j] = qhl_ctanh_f(a[j]);
    }
    measurement_finish();
    measurement_print_f("qhcomplex_ctanh_f", NR_ITERATIONS, ARR_LEN);

    performance_normal();

    return 0;
}
