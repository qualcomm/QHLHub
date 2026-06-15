#if RUN_ON_HVX == 1
/**=============================================================================
@file
 bench_fft_complex_opt_af.c
@brief
 Benchmark for float complex 2^N FFT (ASM opt) and IFFT - macro-free, reports CPC/CPM/USPC/USPM.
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

cfloat_a128_t fft_output_buff[MAX_FFT_WINDOW_SIZE];
cfloat_a128_t fft_temp_output_buff[MAX_FFT_WINDOW_SIZE];
cfloat_a128_t ifft_output_buff[MAX_FFT_WINDOW_SIZE];
float complex *input_data_aligned;
unsigned int  *twiddles_opt;
float complex *twiddles;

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

static void init(uint32_t n_points, uint32_t log2N, float complex *input)
{
    twiddles_opt = memalign(128, ((3 * n_points + (2 * n_points) / 32) * sizeof(unsigned int)));
    twiddles     = memalign(128, n_points * sizeof(float complex));
    input_data_aligned = memalign(128, n_points * sizeof(float complex));

    qhdsp_hvx_fft_gen_twiddles_complex_acqf32(twiddles_opt, n_points);
    qhdsp_hvx_fft_gen_twiddles_complex_acf(twiddles, n_points, log2N);
    memcpy(input_data_aligned, input, n_points * sizeof(float complex));
}

static void cleanup(void)
{
    free(twiddles_opt);
    free(twiddles);
    free(input_data_aligned);
}

static void bench(const float complex *input_data, uint32_t n_points, uint32_t log2N)
{
    double total_cycles, total_us;
    double cpc, cpm, uspc, uspm;
    float complex *out_buff_ptr  = fft_output_buff;
    float complex *temp_out_buff = fft_temp_output_buff;

    // FFT ASM optimized
    total_cycles = 0.0; total_us = 0.0;
    for (uint32_t i = 0; i < NUM_FFT_CALLS; i++)
    {
        hexagon_buffer_cleaninv((uint8_t *)input_data, n_points * sizeof(float complex));
        measurement_start();
        qhdsp_hvx_c1dfft_af_asm_opt((float complex *)input_data, n_points,
                                    (const float *)twiddles_opt,
                                    out_buff_ptr, temp_out_buff);
        measurement_finish();
        total_cycles += measurement_get_cycles();
        total_us     += measurement_get_us();
    }
    cpc  = total_cycles / (double)NUM_FFT_CALLS;
    uspc = total_us     / (double)NUM_FFT_CALLS;
    cpm  = cpc  / (double)n_points;
    uspm = uspc / (double)n_points;
    printf("Benchmark: bench_fft_complex_opt_af (FFT npoints=%u)\n", n_points);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    // IFFT
    total_cycles = 0.0; total_us = 0.0;
    for (uint32_t i = 0; i < NUM_FFT_CALLS; i++)
    {
        hexagon_buffer_cleaninv((uint8_t *)fft_output_buff, n_points * sizeof(float complex));
        measurement_start();
        qhdsp_hvx_c1difft_af(fft_output_buff, n_points, twiddles, ifft_output_buff);
        measurement_finish();
        total_cycles += measurement_get_cycles();
        total_us     += measurement_get_us();
    }
    cpc  = total_cycles / (double)NUM_FFT_CALLS;
    uspc = total_us     / (double)NUM_FFT_CALLS;
    cpm  = cpc  / (double)n_points;
    uspm = uspc / (double)n_points;
    printf("Benchmark: bench_fft_complex_opt_af (IFFT npoints=%u)\n", n_points);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);
}

int main(int argc, char const *argv[])
{
    uint32_t i = 0;
    for (uint32_t fft_window_size = MIN_FFT_WINDOW_SIZE;
         fft_window_size <= MAX_FFT_WINDOW_SIZE;
         fft_window_size *= 2)
    {
        printf("\n----------------------------------------\n");
        printf("Benchmark for FFT (complex ASM opt), num points: %lu\n", (unsigned long)fft_window_size);
        printf("----------------------------------------\n");

        init(fft_window_size, (uint32_t)qhmath_log2_f(fft_window_size), input_test_data_ptrs[i]);
        bench(input_data_aligned, fft_window_size, (uint32_t)qhmath_log2_f(fft_window_size));

        cleanup();

        printf("----------------------------------------\n");
        i++;
    }
    return 0;
}
#else /* __HEXAGON_ARCH__ >= 68 */
#include <stdio.h>
int main(void)
{
    printf("HVX float is not supported for this architecture.\n");
    return 0;
}
#endif /* __HEXAGON_ARCH__ >= 68 */
#else
int main() { return 0; }
#endif // RUN_ON_HVX == 1
