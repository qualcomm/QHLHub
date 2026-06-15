#if RUN_ON_HVX == 1

/**=============================================================================
@file
    bench_modexp_af.c

@brief
    Benchmark for measuring performance of qhmath_hvx_modexp_af function.

    Benchmark measures number of cycles needed for executing
    qhmath_hvx_modexp_af function certain number of times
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

//#define NR_OF_ITERATIONS  10000
#undef VEC_LEN
#define VEC_LEN           10
#undef VEC_MAX_ARR_LEN
#define VEC_MAX_ARR_LEN   100000

static range_float_t ranges0[] =
{
    { -1000.0f, -100.0f  },
    { -100.0f,   100.0f  },
    {  100.0f,   1000.0f }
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
static float input_arr[VEC_MAX_ARR_LEN];
static int32_t k = 25;
static float output[VEC_MAX_ARR_LEN];

int main(void)
{
    uint32_t RANGE_CNT0   = sizeof(ranges0) / sizeof(*ranges0);
    uint32_t RANGE_VECTOR = sizeof(vector_ranges) / sizeof(*vector_ranges);

    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_VECTOR;
        lengths_of_arrays[i] = vector_ranges[range_index].lo
            + (uint32_t)(((float)(vector_ranges[range_index].hi - vector_ranges[range_index].lo))
                         * ((float)rand() / (float)RAND_MAX));
    }

    for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_CNT0;
        input_arr[i] = ranges0[range_index].lo
            + (float)(ranges0[range_index].hi - ranges0[range_index].lo)
              * ((float)rand() / (float)RAND_MAX);
    }

    printf("Benchmark: qhmath_hvx_modexp_af\n");
    double cpc_sum = 0.0, uspc_sum = 0.0;
    uint64_t length_sum = 0;
    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        double cpc = 0.0, uspc = 0.0;
        uint32_t length = lengths_of_arrays[i];
        for (uint32_t j = 0; j < NR_OF_ITERATIONS; ++j)
        {
#if __hexagon__
            //hexagon_buffer_cleaninv((uint8_t *)input_arr, length*sizeof(float));
#endif
            measurement_start();
            qhmath_hvx_modexp_af(input_arr, output, length, k);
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
    bench_modexp_af.c

@brief
    Benchmark for measuring performance of qhmath_modexp_af function.

    Benchmark measures number of cycles needed for executing qhmath_modexp_af function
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



range0 ranges0[] = {
    {-10000.0f, -1.0f},
    {-1.0f, 0.0f},
    {0.0f, 1.0f},
    {1.0f, 10000.0f}
};

range_int32_t ranges1[] = {
  {-127, -1},
  {-1, 0},
  {0, 1},
  {1, 127}
};

const int32_t new_exponent = 5;

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(*ranges0))
#define RANGE_CNT1 (sizeof(ranges1) / sizeof(range_int32_t))

static __attribute__((__aligned__(8))) float a0[ARR_LEN];
static __attribute__((__aligned__(8))) float a1[ARR_LEN];
static __attribute__((__aligned__(8))) float b[ARR_LEN];

int main(int argc, char const *argv[])
{
    for (uint32_t i = 0; i < ARR_LEN; ++i)
    {
        uint32_t range_index0 = i % RANGE_CNT0;
        float lo0 = ranges0[range_index0].lo;
        float hi0 = ranges0[range_index0].hi;
        a0[i] = lo0 + (hi0 - lo0) * ((float)rand() / (float)RAND_MAX);

        uint32_t range_index1 = i % RANGE_CNT1;
        int32_t lo1 = ranges1[range_index1].lo;
        int32_t hi1 = ranges1[range_index1].hi;
        a1[i] = lo1 + (int32_t)((float)(hi1 - lo1) * ((float)rand() / (float)RAND_MAX));
    }

    qhmath_modexp_af(a0, b, ARR_LEN, new_exponent);

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        qhmath_modexp_af(a0, b, ARR_LEN, new_exponent);
    }
    measurement_finish();

    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
    printf("Benchmark: qhmath_modexp_af  (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}

#endif // RUN_ON_HVX == 1
