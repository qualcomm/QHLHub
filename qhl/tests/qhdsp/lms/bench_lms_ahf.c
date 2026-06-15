#if RUN_ON_HVX == 1
/**=============================================================================
@file
    bench_lms_ahf.c

@brief
    Benchmark for measuring performance of qhdsp_hvx_lms_ahf function.
    Macro-free version — reports CPC/CPM/USPC/USPM.

Copyright (c) 2020 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#if __HEXAGON_ARCH__ >= 68

#include <stdio.h>
#include <stdlib.h>
#include <hexagon_cache.h>
#include <string.h>
#include "qhdsp_hvx.h"
#include "qhl_common.h"

//#define NR_OF_ITERATIONS 10000

#undef ARR_LEN
#define ARR_LEN 4096

static range_float_t ranges0[] =
{
    { -1.0f,   -0.001  },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

static __fp16 input[ARR_LEN];
static __fp16 ydes[ARR_LEN];
static __fp16 rate = 0.0001f;
static __fp16 __attribute__((aligned(128))) states[ARR_LEN];
static __fp16 __attribute__((aligned(128))) coeffs[ARR_LEN];
static __fp16 error[ARR_LEN];
static __fp16 output[ARR_LEN];
static __fp16 orig_coeffs[ARR_LEN];

#define RANGE_CNT0   (sizeof(ranges0)/sizeof(*ranges0))

int main(void)
{
    double cpc, cpm, uspc, uspm;

    printf("Benchmark for qhdsp_hvx_lms_ahf function:\n");

    INIT_INPUT_FLOAT16(input, ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX)
    INIT_INPUT_FLOAT16(orig_coeffs, ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX)
    INIT_INPUT_FLOAT16(ydes, ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX)

    for (uint32_t i = 256; i <= ARR_LEN; i += i)
    {
        for (uint32_t j = 64; j <= i; j += j)
        {
            double total_cycles = 0.0, total_us = 0.0;
            memset(states, 0, sizeof(__fp16)*ARR_LEN);
            memcpy(coeffs, orig_coeffs, sizeof(__fp16)*ARR_LEN);

            for (uint32_t k = 0; k < NR_OF_ITERATIONS; ++k)
            {
                /*hexagon_buffer_cleaninv((uint8_t *)input,
                                        i*sizeof(__fp16));*/
                measurement_start();
                qhdsp_hvx_lms_ahf(input, ydes, &rate, j, states,
                                  coeffs, error, output, i);
                measurement_finish();
                total_cycles += measurement_get_cycles();
                total_us     += measurement_get_us();
            }

            cpc  = total_cycles / (double)NR_OF_ITERATIONS;
            uspc = total_us     / (double)NR_OF_ITERATIONS;
            cpm  = cpc  / (double)i;
            uspm = uspc / (double)i;

            printf("Benchmark: bench_lms_ahf (input=%u taps=%u)\n", i, j);
            printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
            printf("  CPM  (cycles/element) : %10.4f\n", cpm);
            printf("  USPC (us/call)        : %10.6f\n", uspc);
            printf("  USPM (us/element)     : %10.6f\n", uspm);
        }

        printf("\n");
    }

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
int main() { return 0; }
#endif // RUN_ON_HVX == 1
