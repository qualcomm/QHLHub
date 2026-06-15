#if RUN_ON_HVX == 1

/**=============================================================================
@file
    bench_div_af.c

@brief
    Benchmark for measuring performance of qhmath_hvx_div_af function.

    Benchmark measures number of cycles needed for executing
    qhmath_hvx_div_af function certain number of times
    on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

Copyright (c) 2020 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#if __HEXAGON_ARCH__ >= 68

#include <stdio.h>
#include <stdlib.h>
#include "qhl_common.h"
#include "qhmath_hvx.h"

//#define NR_OF_ITERATIONS 10000
#undef VEC_LEN
#define VEC_LEN          10
#undef VEC_MAX_ARR_LEN
#define VEC_MAX_ARR_LEN  100000

static range_float_t ranges0[] =
{
    { -100.0f, -1.0f   },
    { -1.0f,   -0.0f   },
    {  0.0f,    1.0f   },
    {  1.0f,    100.0f },
    { -50.0f,  -0.0f   },
    {  0.0f,    50.0f  },
    {  0.0f,    5.0f   },
    {  5.0f,    20.0f  }
};

static range_float_t ranges1[] =
{
    { -100.0f, -1.0f   },
    { -1.0f,   -0.0f   },
    {  0.0f,    1.0f   },
    {  1.0f,    100.0f },
    {  50.0f,   0.0f   },
    { -0.0f,   -50.0f  },
    {  5.0f,    20.0f  },
    {  0.0f,    5.0f   }
};

static range_uint32_t vector_ranges[] =
{
    { 0,     10     },
    { 10,    100    },
    { 100,   1000   },
    { 1000,  10000  },
    { 10000, 100000 }
};

static uint32_t lengths_of_arrays[VEC_LEN];
static float n_arr[VEC_MAX_ARR_LEN];
static float d_arr[VEC_MAX_ARR_LEN];
static float output[VEC_MAX_ARR_LEN];

int main(void)
{
    /* Initialize lengths_of_arrays from vector_ranges */
    uint32_t range_vector = sizeof(vector_ranges)/sizeof(*vector_ranges);
    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        uint32_t idx = i % range_vector;
        lengths_of_arrays[i] = vector_ranges[idx].lo + (uint32_t)((double)(vector_ranges[idx].hi - vector_ranges[idx].lo) * rand() / RAND_MAX);
    }

    /* Initialize n_arr from ranges0 */
    uint32_t range_cnt0 = sizeof(ranges0)/sizeof(*ranges0);
    for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
    {
        uint32_t idx = i % range_cnt0;
        n_arr[i] = ranges0[idx].lo + (float)((double)(ranges0[idx].hi - ranges0[idx].lo) * rand() / RAND_MAX);
    }

    /* Initialize d_arr from ranges1 */
    uint32_t range_cnt1 = sizeof(ranges1)/sizeof(*ranges1);
    for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
    {
        uint32_t idx = i % range_cnt1;
        d_arr[i] = ranges1[idx].lo + (float)((double)(ranges1[idx].hi - ranges1[idx].lo) * rand() / RAND_MAX);
    }

    printf("Benchmark: qhmath_hvx_div_af\n");
    double cpc_sum = 0.0, uspc_sum = 0.0;
    uint64_t length_sum = 0;
    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        double cpc = 0.0, uspc = 0.0;
        uint32_t length = lengths_of_arrays[i];
        for (uint32_t j = 0; j < NR_OF_ITERATIONS; ++j)
        {
#if __hexagon__
            //hexagon_buffer_cleaninv((uint8_t *)n_arr, length*sizeof(float));
            //hexagon_buffer_cleaninv((uint8_t *)d_arr, length*sizeof(float));
#endif
            measurement_start();
            qhmath_hvx_div_af(n_arr, d_arr, output, length);
            measurement_finish();
            cpc  += measurement_get_cycles();
            uspc += measurement_get_us();
        }
        cpc  /= (double)NR_OF_ITERATIONS;
        uspc /= (double)NR_OF_ITERATIONS;
        double cpm  = cpc  / (double)length;
        double uspm = uspc / (double)length;
        length_sum += length;
        cpc_sum    += cpc;
        uspc_sum   += uspc;
        printf("  %11.4f CPC %11.4f USPC | %11.4f CPM %11.4f USPM | vector length = %u\n",
               cpc, uspc, cpm, uspm, length);
    }
    double cpm_sum  = cpc_sum  / (double)length_sum;
    double uspm_sum = uspc_sum / (double)length_sum;
    printf("\nSummary:\n");
    printf("  %11.4f CPC %11.4f USPC | %11.4f CPM %11.4f USPM | total elements = %llu\n",
           cpc_sum, uspc_sum, cpm_sum, uspm_sum, (unsigned long long)length_sum);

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

#else

/**=============================================================================
@file
    bench_div_af.c

@brief
    Benchmark for measuring performance of qhmath_div_af function.

    Benchmark measures number of cycles needed for executing qhmath_div_af function
    certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

Copyright (c) 2019 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "qhl_common.h"
#include "qhmath.h"

#define ARR_LEN 1024
#define NR_ITERATIONS 10000

typedef struct
{
    float lo;
    float hi;
} range0;

typedef struct
{
    float lo;
    float hi;
} range1;

range0 ranges0[] = {
    {-1e+25f, 1e+25f},
    {-1e+25f, 1e+25f}
};

range1 ranges1[] = {
    {-1e+25f, 1e+25f},
    {-1e+25f, 1e+25f}
};

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(range0))
#define RANGE_CNT1 (sizeof(ranges1) / sizeof(range1))

static __attribute__((__aligned__(8))) float a0[ARR_LEN];
static __attribute__((__aligned__(8))) float a1[ARR_LEN];
static __attribute__((__aligned__(8))) float a2[ARR_LEN];

int main(int argc, char const *argv[])
{
    for (uint32_t i = 0; i < ARR_LEN; ++i)
    {
        uint32_t idx0 = i % RANGE_CNT0;
        a0[i] = ranges0[idx0].lo + (ranges0[idx0].hi - ranges0[idx0].lo) * ((float)rand() / (float)RAND_MAX);
        uint32_t idx1 = i % RANGE_CNT1;
        a1[i] = ranges1[idx1].lo + (ranges1[idx1].hi - ranges1[idx1].lo) * ((float)rand() / (float)RAND_MAX);
    }

    qhmath_div_af(a0, a1, a2, ARR_LEN);

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        qhmath_div_af(a0, a1, a2, ARR_LEN);
    }
    measurement_finish();

    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
    printf("Benchmark: qhmath_div_af  (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}

#endif // RUN_ON_HVX == 1
