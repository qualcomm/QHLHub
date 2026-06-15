#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**=============================================================================
@file
    bench_sin_h.c

@brief
    Benchmark for measuring performance of qhmath_sin_h function.

    Benchmark measures number of cycles needed for executing qhmath_sin_h function
    certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

Copyright (c) 2019 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>

#include "qhl_common.h"
#include "qhmath.h"

#define ARR_LEN 1024
#define NR_ITERATIONS 10000

#define N_SAMPLES            (1<<16)
#define MAX_INT_16_NUM_F     32768.0

static int16_t a[N_SAMPLES];
static int16_t r[N_SAMPLES];
static int16_t expect_output_array[N_SAMPLES];
static int16_t error[N_SAMPLES];

void gen_sin_test(void)
{
    float x_input_f_0_1;
    int16_t x_input_int;
    float result_float;

    for (int i = -N_SAMPLES/2; i < N_SAMPLES/2; i++)
    {
        x_input_int = (int16_t) i;
        a[i + N_SAMPLES/2] = i;
        x_input_f_0_1 = ((float) x_input_int)/MAX_INT_16_NUM_F;
        result_float = qhmath_sin_f(x_input_f_0_1 * 2 * M_PI);
        expect_output_array[i + N_SAMPLES/2] = (int16_t) (result_float * MAX_INT_16_NUM_F);
    }
}

int main(int argc, char const *argv[])
{
    float avg_error = 0.0;

    puts("Benchmark of qhmath_sin_h(x)");

    gen_sin_test();

    r[0] = qhmath_sin_h(a[0]);

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        for (int j = 0; j < N_SAMPLES; ++j)
        {
            r[j] = qhmath_sin_h(a[j]);
        }
    }
    measurement_finish();

    int16_t max_error = 0;
    for (int i = 0; i  < N_SAMPLES; i++)
    {
        error[i] = abs(r[i] - expect_output_array[i]);
        avg_error += error[i];

        if (max_error < error[i])
        {
            max_error = error[i];
        }
    }
    avg_error /= N_SAMPLES;

    printf("MAX error: %d \n", max_error);
    printf("AVG error: %f \n", avg_error);

    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
    printf("Benchmark: qhmath_sin_h  (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}
#endif // RUN_ON_HVX == 1
