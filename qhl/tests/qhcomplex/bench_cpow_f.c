#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**=============================================================================
@file
    bench_cpow_f.c

@brief
    Benchmark of qhcomplex_cpow_f function.

Copyright (c) 2019 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#include <stdio.h>
#include <stdlib.h>

#include "qhl_common.h"
#include "qhcomplex.h"

#define ARR_LEN         1024
#define NR_ITERATIONS   10000
#define VEC_LEN         10
#define VEC_MAX_ARR_LEN 100000

typedef struct
{
    float lo; // Lowest value
    float hi; // Highest value
} range;

range ranges[] = {
    { 0.0f,    0.0002f },
    { 0.0002f, 0.2f    },
    { 0.2f,    0.69f   },
    { 0.69f,   10.0f   },
    { 10.0f,   88.72f  },
    { 88.72f,  200.0f  }
};

#define RANGE_CNT (sizeof(ranges) / sizeof(*ranges))

static float complex a[ARR_LEN];
static float complex b[ARR_LEN];
static float complex r[ARR_LEN];

int main(int argc, char const *argv[])
{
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

        real = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
        imag = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
        b[i] = _F_COMPLEX_(real, imag);
    }

    // warm-up
    for (int j = 0; j < ARR_LEN; ++j)
        r[j] = qhcomplex_cpow_f(a[j], b[j]);

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        for (int j = 0; j < ARR_LEN; ++j)
            r[j] = qhcomplex_cpow_f(a[j], b[j]);
    }
    measurement_finish();
    measurement_print_f("qhcomplex_cpow_f", NR_ITERATIONS, ARR_LEN);

    performance_normal();

    return 0;
}
#endif // RUN_ON_HVX == 1
