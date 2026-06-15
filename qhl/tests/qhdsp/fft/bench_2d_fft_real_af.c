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

static float *input_data_aligned = NULL;
static float complex *fft_output_buff = NULL;
static float *ifft_output_buff = NULL;
static float complex *twiddle1 = NULL;
static float complex *twiddle2 = NULL;

static FILE *fp_in = NULL;

void init(uint32_t n_points, uint32_t log2N)
{
    input_data_aligned = memalign(128, n_points*n_points*sizeof(float));
    fft_output_buff    = memalign(128, n_points*n_points*sizeof(float complex));
    ifft_output_buff   = memalign(128, n_points*n_points*sizeof(float));
    twiddle1           = memalign(128, n_points*sizeof(float complex));
    twiddle2           = memalign(128, (n_points*sizeof(float complex))/2);

    fp_in = fopen("../../tests/qhdsp/fft/test_data/2D_FFT_inputs/fft2D_float_real_test_data_HVX_in256x256.dat", "rb");
    if(fp_in == NULL) {
        printf("\nInput file doesn't exist!\n");
        exit(-1);
    }

    float *pin = input_data_aligned;
    for (uint32_t i = 0; i < n_points; i++) {
        fread(pin, sizeof(float), n_points, fp_in);
        pin += n_points;
    }
    fclose(fp_in);

    qhdsp_hvx_2D_fft_gen_twiddles_real_acf(twiddle1, twiddle2, n_points, log2N);
}

void bench(const float *input_data, uint32_t n_points, uint32_t log2N)
{
    double total_cycles, total_us;
    double cpc, cpm, uspc, uspm;

    hexagon_buffer_cleaninv((uint8_t*)input_data, n_points*n_points*sizeof(float));

    // FFT
    total_cycles = 0.0; total_us = 0.0;
    for(uint32_t i = 0; i < NUM_FFT_CALLS; i++) {
        measurement_start();
        qhdsp_hvx_r2dfft_af(input_data, n_points, twiddle1, twiddle2, fft_output_buff);
        measurement_finish();
        total_cycles += measurement_get_cycles();
        total_us     += measurement_get_us();
    }
    cpc  = total_cycles / (double)NUM_FFT_CALLS;
    uspc = total_us     / (double)NUM_FFT_CALLS;
    cpm  = cpc  / (double)(n_points * n_points);
    uspm = uspc / (double)(n_points * n_points);
    printf("Benchmark: bench_2d_fft_real_af (FFT npoints=%u x %u)\n", n_points, n_points);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    // IFFT
    total_cycles = 0.0; total_us = 0.0;
    hexagon_buffer_cleaninv((uint8_t*)fft_output_buff, n_points*n_points*sizeof(float complex));

    for(uint32_t i = 0; i < NUM_FFT_CALLS; i++) {
        measurement_start();
        qhdsp_hvx_r2difft_af(fft_output_buff, n_points, twiddle1, twiddle2, ifft_output_buff);
        measurement_finish();
        total_cycles += measurement_get_cycles();
        total_us     += measurement_get_us();
    }
    cpc  = total_cycles / (double)NUM_FFT_CALLS;
    uspc = total_us     / (double)NUM_FFT_CALLS;
    cpm  = cpc  / (double)(n_points * n_points);
    uspm = uspc / (double)(n_points * n_points);
    printf("Benchmark: bench_2d_fft_real_af (IFFT npoints=%u x %u)\n", n_points, n_points);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);
}

int main()
{
    printf("\n----------------------------------------\n");
    printf("Benchmark for 2D FFT (float real): %u\n", FFT_WINDOW_SIZE);
    printf("----------------------------------------\n");

    const uint32_t log2N = qhmath_log2_f(FFT_WINDOW_SIZE);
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
