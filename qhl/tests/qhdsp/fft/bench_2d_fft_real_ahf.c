#if RUN_ON_HVX == 1
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include "qhcomplex.h"
#include "qhmath.h"
#include "qhdsp_test_common.h"
#include "qhdsp_hvx.h"
#include "qhdsp_hvx_common.h"
#include "qhl_common.h"

#undef NR_OF_ITERATIONS

#undef NR_OF_ITERATIONS

#define NR_OF_ITERATIONS 10000
#define MAX_FFT_WINDOW_SIZE 4096
#define FFT_WINDOW_SIZE 256
#define NUM_FFT_CALLS NR_OF_ITERATIONS

static __fp16 *input_data_aligned = NULL;
static qhl_cfloat16_a128_t *fft_output_buff = NULL;
static __fp16 *ifft_output_buff = NULL;
static qhl_cfloat16_t *twiddle1 = NULL;
static qhl_cfloat16_t *twiddle2 = NULL;

static FILE *fp_in = NULL;

// scale factors (same as original)
static __fp16 scale_factors[] =
{
    (__fp16)(32768.0 / (float)(1 << (2*7))),
    (__fp16)(32768.0 / (float)(1 << (2*8))),
    (__fp16)(32768.0 / (float)(1 << (2*9))),
    (__fp16)(32768.0 / (float)(1 << (2*10))),
    (__fp16)(32768.0 / (float)(1 << (2*11)))
};

static __fp16 recip_scale_factors[] =
{
    (__fp16)((float)(1 << (2*7)) / 32768.0),
    (__fp16)((float)(1 << (2*8)) / 32768.0),
    (__fp16)((float)(1 << (2*9)) / 32768.0),
    (__fp16)((float)(1 << (2*10)) / 32768.0),
    (__fp16)((float)(1 << (2*11)) / 32768.0)
};

void init(uint32_t n_points, uint32_t log2N)
{
    input_data_aligned = memalign(128, n_points*n_points*sizeof(__fp16)*2);
    fft_output_buff    = memalign(128, n_points*n_points*sizeof(qhl_cfloat16_t));
    ifft_output_buff   = memalign(128, n_points*n_points*sizeof(__fp16));
    twiddle1           = memalign(128, n_points*sizeof(qhl_cfloat16_t));
    twiddle2           = memalign(128, (n_points*sizeof(qhl_cfloat16_t))/2);

    fp_in = fopen("../../tests/qhdsp/fft/test_data/2D_FFT_inputs/fft2D_float_real_test_data_HVX_in256x256.dat", "rb");
    if (!fp_in) {
        printf("Input file doesn't exist!\n");
        exit(-1);
    }

    float val_f32;
    __fp16 *pin = input_data_aligned;

    for (uint32_t i = 0; i < n_points; i++) {
        for (uint32_t j = 0; j < n_points; j++) {
            fread(&val_f32, sizeof(float), 1, fp_in);
            *pin++ = (__fp16)val_f32;
        }
    }
    fclose(fp_in);

    qhdsp_hvx_2D_fft_gen_twiddles_real_achf(twiddle1, twiddle2, n_points, log2N);
}

void bench(const __fp16 *input_data, uint32_t n_points, uint32_t log2N)
{
    double total_cycles, total_us;
    double cpc, cpm, uspc, uspm;

    hexagon_buffer_cleaninv((uint8_t*)input_data, n_points*n_points*sizeof(__fp16));

    // FFT
    total_cycles = 0.0; total_us = 0.0;
    for(uint32_t i=0;i<NUM_FFT_CALLS;i++){
        measurement_start();
        qhdsp_hvx_r2dfft_ahf(input_data, n_points, twiddle1, twiddle2,
                             fft_output_buff, &scale_factors[log2N - 7]);
        measurement_finish();
        total_cycles += measurement_get_cycles();
        total_us     += measurement_get_us();
    }
    cpc  = total_cycles / (double)NUM_FFT_CALLS;
    uspc = total_us     / (double)NUM_FFT_CALLS;
    cpm  = cpc  / (double)(n_points * n_points);
    uspm = uspc / (double)(n_points * n_points);
    printf("Benchmark: bench_2d_fft_real_ahf (FFT npoints=%u x %u)\n", n_points, n_points);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    // IFFT
    total_cycles = 0.0; total_us = 0.0;
    hexagon_buffer_cleaninv((uint8_t*)fft_output_buff, n_points*n_points*sizeof(qhl_cfloat16_t));

    for(uint32_t i=0;i<NUM_FFT_CALLS;i++){
        measurement_start();
        qhdsp_hvx_r2difft_ahf(fft_output_buff, n_points, twiddle1, twiddle2,
                              ifft_output_buff, &recip_scale_factors[log2N - 7]);
        measurement_finish();
        total_cycles += measurement_get_cycles();
        total_us     += measurement_get_us();
    }
    cpc  = total_cycles / (double)NUM_FFT_CALLS;
    uspc = total_us     / (double)NUM_FFT_CALLS;
    cpm  = cpc  / (double)(n_points * n_points);
    uspm = uspc / (double)(n_points * n_points);
    printf("Benchmark: bench_2d_fft_real_ahf (IFFT npoints=%u x %u)\n", n_points, n_points);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);
}

int main()
{
    printf("\n----------------------------------------\n");
    printf("Benchmark for 2D FFT (half float real): %u\n", FFT_WINDOW_SIZE);
    printf("----------------------------------------\n");

    uint32_t log2N = qhmath_log2_f(FFT_WINDOW_SIZE);
    init(FFT_WINDOW_SIZE, log2N);
    bench(input_data_aligned, FFT_WINDOW_SIZE, log2N);

    free(input_data_aligned);
    free(fft_output_buff);
    free(ifft_output_buff);
    free(twiddle1);
    free(twiddle2);

    printf("----------------------------------------\n");
    return 0;
}
#else
int main() { return 0; }
#endif // RUN_ON_HVX == 1
