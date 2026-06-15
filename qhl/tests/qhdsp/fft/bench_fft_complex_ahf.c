#if RUN_ON_HVX == 1
/**=============================================================================
@file
 bench_fft_complex_ahf.c
@brief
 Benchmark for half precision float point complex 2^N FFT and IFFT - macro-free, reports CPC/CPM/USPC/USPM.
=============================================================================*/

#if __HEXAGON_ARCH__ >= 68

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include "qhcomplex.h"
#include "qhmath.h"
#include "fft_float_complex_test_data_HVX.h"
#include "qhdsp_test_common.h"
#include "qhdsp_hvx.h"
#include "qhdsp_hvx_common.h"
#include "qhl_common.h"

#undef NR_OF_ITERATIONS

#undef NR_OF_ITERATIONS

#define NR_OF_ITERATIONS 10000
#define MIN_FFT_WINDOW_SIZE 64
#define MAX_FFT_WINDOW_SIZE 4096
#define NUM_FFT_CALLS NR_OF_ITERATIONS

qhl_cfloat16_a128_t fft_output_buff[MAX_FFT_WINDOW_SIZE];
qhl_cfloat16_a128_t fft_temp_output_buff[MAX_FFT_WINDOW_SIZE];
qhl_cfloat16_a128_t ifft_output_buff[MAX_FFT_WINDOW_SIZE];

qhl_cfloat16_t *input_data_aligned;
qhl_cfloat16_t *twiddles;

float complex* input_test_data_ptrs[] =
{
    fft_complex_HVX_test_x64,
    fft_complex_HVX_test_x128,
    fft_complex_HVX_test_x256,
    fft_complex_HVX_test_x512,
    fft_complex_HVX_test_x1024,
    fft_complex_HVX_test_x2048,
    fft_complex_HVX_test_x4096
};

void init(uint32_t n_points, uint32_t log2N, float complex *input)
{
    twiddles = memalign(128, n_points * sizeof(qhl_cfloat16_t));
    input_data_aligned = memalign(128, n_points * sizeof(qhl_cfloat16_t));

    qhdsp_hvx_fft_gen_twiddles_complex_achf(twiddles, n_points, log2N);

    float     *src = (float*) input;
    __fp16    *dst = (__fp16*) input_data_aligned;

    for(uint32_t i=0;i<n_points;i++)
    {
        *dst++ = (__fp16)(*src++); // real
        *dst++ = (__fp16)(*src++); // imag
    }
}

void cleanup(void)
{
    free(twiddles);
    free(input_data_aligned);
}

void bench(const qhl_cfloat16_t *input_data,
           uint32_t n_points,
           uint32_t log2N)
{
    double total_cycles, total_us;
    double cpc, cpm, uspc, uspm;
    qhl_cfloat16_t *out_ptr  = fft_output_buff;

    // FFT
    total_cycles = 0.0; total_us = 0.0;
    for(uint32_t i=0;i<NUM_FFT_CALLS;i++)
    {
        hexagon_buffer_cleaninv((uint8_t*)input_data,
                                n_points*sizeof(qhl_cfloat16_t));
        measurement_start();
        qhdsp_hvx_c1dfft_ahf( (qhl_cfloat16_t*)input_data,
                              n_points,
                              twiddles,
                              out_ptr );
        measurement_finish();
        total_cycles += measurement_get_cycles();
        total_us     += measurement_get_us();
    }
    cpc  = total_cycles / (double)NUM_FFT_CALLS;
    uspc = total_us     / (double)NUM_FFT_CALLS;
    cpm  = cpc  / (double)n_points;
    uspm = uspc / (double)n_points;
    printf("Benchmark: bench_fft_complex_ahf (FFT npoints=%u)\n", n_points);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    // IFFT
    total_cycles = 0.0; total_us = 0.0;
    for(uint32_t i=0;i<NUM_FFT_CALLS;i++)
    {
        hexagon_buffer_cleaninv((uint8_t*)fft_output_buff,
                                n_points*sizeof(qhl_cfloat16_t));
        measurement_start();
        qhdsp_hvx_c1difft_ahf(fft_output_buff,
                              n_points,
                              twiddles,
                              ifft_output_buff);
        measurement_finish();
        total_cycles += measurement_get_cycles();
        total_us     += measurement_get_us();
    }
    cpc  = total_cycles / (double)NUM_FFT_CALLS;
    uspc = total_us     / (double)NUM_FFT_CALLS;
    cpm  = cpc  / (double)n_points;
    uspm = uspc / (double)n_points;
    printf("Benchmark: bench_fft_complex_ahf (IFFT npoints=%u)\n", n_points);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);
}

int main(int argc, char const *argv[])
{
    uint32_t i = 0;

    for(uint32_t fft_window_size = MIN_FFT_WINDOW_SIZE;
        fft_window_size <= MAX_FFT_WINDOW_SIZE;
        fft_window_size *= 2)
    {
        printf("\n--------------------------------------------\n");
        printf("Benchmark COMPLEX Half-Float FFT: %u points\n",
               fft_window_size);
        printf("--------------------------------------------\n");

        init(fft_window_size,
             (uint32_t)qhmath_log2_f(fft_window_size),
             input_test_data_ptrs[i]);

        bench(input_data_aligned,
              fft_window_size,
              (uint32_t)qhmath_log2_f(fft_window_size));

        cleanup();
        i++;
    }

    return 0;
}

#else   // __HEXAGON_ARCH__ >= 68

#include <stdio.h>
int main(void)
{
    printf("HVX float16 not supported on this architecture.\n");
    return 0;
}

#endif  // __HEXAGON_ARCH__ >= 68
#else
int main() { return 0; }
#endif // RUN_ON_HVX == 1
