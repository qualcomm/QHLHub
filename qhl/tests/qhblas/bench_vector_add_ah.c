#if RUN_ON_HVX == 1
/**=============================================================================
@file
    bench_vector_add_ah.c

@brief
    Benchmark for measuring performance of qhblas_hvx_vector_add_ah function.

    Benchmark measures number of cycles needed for executing
    qhblas_hvx_vector_add_ah function certain number of times
    on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

Copyright (c) 2020 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "qhl_common.h"
#include "qhmath.h"
#include "qhblas_hvx.h"

//#define NR_OF_ITERATIONS 10000
#undef VEC_LEN
#undef VEC_LEN
#define VEC_LEN 10
#undef VEC_MAX_ARR_LEN
#undef VEC_MAX_ARR_LEN
#define VEC_MAX_ARR_LEN 100000

//typedef struct { int16_t lo; int16_t hi; } range_int16_t;
//typedef struct { uint32_t lo; uint32_t hi; } range_uint32_t;

static range_int16_t ranges0[] =
{
    {  INT16_MIN, -1000      },
    { -1000,       1000      },
    {  1000,       INT16_MAX }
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
static int16_t input_arr1[VEC_MAX_ARR_LEN];
static int16_t input_arr2[VEC_MAX_ARR_LEN];
static int16_t output[VEC_MAX_ARR_LEN];

#define RANGE_CNT0   (sizeof(ranges0)/sizeof(*ranges0))
#define RANGE_VECTOR (sizeof(vector_ranges)/sizeof(*vector_ranges))

int main(void)
{
    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_VECTOR;
        uint32_t lo = vector_ranges[range_index].lo;
        uint32_t hi = vector_ranges[range_index].hi;
        lengths_of_arrays[i] = lo + ((uint32_t)(((float)(hi - lo)) * (ABSF((float)rand() / (float)RAND_MAX))));
    }

    for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_CNT0;
        int16_t lo = ranges0[range_index].lo;
        int16_t hi = ranges0[range_index].hi;
        input_arr1[i] = lo + ((int16_t)(((float)(hi - lo)) * (((float)rand() / (float)RAND_MAX))));
    }

    for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_CNT0;
        int16_t lo = ranges0[range_index].lo;
        int16_t hi = ranges0[range_index].hi;
        input_arr2[i] = lo + ((int16_t)(((float)(hi - lo)) * (((float)rand() / (float)RAND_MAX))));
    }

    performance_high();
    printf("Benchmark for qhblas_hvx_vector_add_ah function:\n");

    double cpc_sum = 0.0;
    double uspc_sum = 0.0;
    uint64_t length_sum = 0;
    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        double cpc = 0.0, uspc = 0.0;
        uint32_t length = lengths_of_arrays[i];
        for (uint32_t j = 0; j < NR_OF_ITERATIONS; ++j)
        {
#if __hexagon__
            //hexagon_buffer_cleaninv((uint8_t *)input_arr1, length*sizeof(int16_t));
            //hexagon_buffer_cleaninv((uint8_t *)input_arr2, length*sizeof(int16_t));
#endif
            measurement_start();
            qhblas_hvx_vector_add_ah(input_arr1, input_arr2, output, length);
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

    performance_normal();
    return 0;
}
#else
/**=============================================================================
@file
    bench_vector_add_ah.c

@brief
    Benchmark for measuring performance of qhblas_vector_add_ah function.

    Benchmark measures number of cycles needed for executing qhblas_vector_add_ah function
    certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

Copyright (c) 2019 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdint.h>
#include "qhl_common.h"
#include "qhmath.h"
#include "qhblas.h"
#if __hexagon
#include <hexagon_cache.h>
#endif

#define ARR_LEN         1024
#define NR_ITERATIONS   10000
#undef VEC_LEN
#undef VEC_LEN
#define VEC_LEN         10
#undef VEC_MAX_ARR_LEN
#undef VEC_MAX_ARR_LEN
#define VEC_MAX_ARR_LEN 100000

//typedef struct { int16_t lo; int16_t hi; } range_uint16_t;
//typedef struct { uint32_t lo; uint32_t hi; } range_uint32_t;

static range_uint16_t ranges0[] = {
    {  INT16_MIN, -1000      },
    { -1000,       1000      },
    {  1000,       INT16_MAX }
};

static range_uint32_t vector_ranges[] = {
    { 0,     10     },
    { 10,    100    },
    { 100,   1000   },
    { 1000,  10000  },
    { 10000, 100000 }
};

#define RANGE_CNT0   (sizeof(ranges0)/sizeof(range_uint16_t))
#define RANGE_VECTOR (sizeof(vector_ranges)/sizeof(range_uint32_t))

static uint32_t lengths_of_arrays[VEC_LEN];
static __attribute__((__aligned__(8))) int16_t input_arr1[VEC_MAX_ARR_LEN];
static __attribute__((__aligned__(8))) int16_t input_arr2[VEC_MAX_ARR_LEN];
static __attribute__((__aligned__(8))) int16_t output[VEC_MAX_ARR_LEN];

int main(void)
{
    // initialize lengths
    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_VECTOR;
        uint32_t lo = vector_ranges[range_index].lo;
        uint32_t hi = vector_ranges[range_index].hi;
        lengths_of_arrays[i] = lo + (uint32_t)(((float)(hi - lo)) * (fabsf((float)rand() / (float)RAND_MAX)));
    }

    // initialize input arrays
    for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_CNT0;
        int16_t lo = ranges0[range_index].lo;
        int16_t hi = ranges0[range_index].hi;
        input_arr1[i] = lo + (int16_t)(((float)(hi - lo)) * ((float)rand() / (float)RAND_MAX));
        input_arr2[i] = lo + (int16_t)(((float)(hi - lo)) * ((float)rand() / (float)RAND_MAX));
    }

    printf("Benchmark for qhblas_vector_add_ah function:\n");

    double cpc_sum = 0.0;
    double cpm_sum = 0.0;
    double uspc_sum = 0.0;
    double uspm_sum = 0.0;
    uint64_t length_sum = 0;

    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        double cpc = 0.0;
        double uspc = 0.0;
        uint32_t length = lengths_of_arrays[i];

        for (uint32_t j = 0; j < NR_ITERATIONS; ++j)
        {
#if __hexagon
            //hexagon_buffer_cleaninv((uint8_t *)input_arr1, length*sizeof(int16_t));
            //hexagon_buffer_cleaninv((uint8_t *)input_arr2, length*sizeof(int16_t));
#endif
            measurement_start();
            qhblas_vector_add_ah(input_arr1, input_arr2, output, length);
            measurement_finish();
            cpc += measurement_get_cycles();
            uspc += measurement_get_us();
        }

        cpc /= (double)NR_ITERATIONS;
        double cpm = cpc / (double)length;
        uspc /= (double)NR_ITERATIONS;
        double uspm = uspc / (double)length;
        length_sum += length;
        cpc_sum += cpc;
        uspc_sum += uspc;
        printf("  %11.4f CPC %11.4f USPC | %11.4f CPM %11.4f USPM | vector length = %u\n",
               cpc, uspc, cpm, uspm, length);
    }

    cpm_sum = cpc_sum / (double)length_sum;
    uspm_sum = uspc_sum / (double)length_sum;
    printf("\nSummary:\n");
    printf("  %11.4f CPC %11.4f USPC | %11.4f CPM %11.4f USPM | total elements = %llu\n",
           cpc_sum, uspc_sum, cpm_sum, uspm_sum, (unsigned long long)length_sum);

    return 0;
}
#endif
