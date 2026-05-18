
//=============================================================================
// @file
// bench_fft_real_af.c
// @brief
// Benchmark-only harness for real 2^N FFT/IFFT.
// Reports CPC/performance via measurement_*; no SNR.
//=============================================================================

#include <stdio.h>
#if __hexagon__
  #include <stdlib.h>
  #include "qhmath.h"
  #include "qhcomplex.h"
#else
  #include <math.h>
  #include <complex.h>
  #include <malloc.h>
#endif
#include "qhdsp.h"
#include "qhdsp_fft_internal.h"
#include "test_data/fft_real_test_data.h"   // real test vectors [1](https://qualcomm-my.sharepoint.com/personal/samridha_qti_qualcomm_com/Documents/Microsoft%20Copilot%20Chat%20Files/test_bench_fft_real.c)
#include "qhdsp_fft_real.h"                 // r1dfft_f prototypes [1](https://qualcomm-my.sharepoint.com/personal/samridha_qti_qualcomm_com/Documents/Microsoft%20Copilot%20Chat%20Files/test_bench_fft_real.c)
#include "qhdsp_ifft_real.h"                // r1difft_f prototypes [1](https://qualcomm-my.sharepoint.com/personal/samridha_qti_qualcomm_com/Documents/Microsoft%20Copilot%20Chat%20Files/test_bench_fft_real.c)
#include "qhdsp_common.h"
#include "qhl_common.h"

// ---- Globals ----
static float *Input;
static float complex *Output;
static float complex *Output_ASM;
static float complex *Wtwiddle1;
static float complex *Wtwiddle2;
static float *IFFT_output;
static float *IFFT_output_ASM;

// Test data pointers per size
static float* inputTestDataPtrs[] = {
  (float *)fft_test_x2,    (float *)fft_test_x4,    (float *)fft_test_x8,
  (float *)fft_test_x16,   (float *)fft_test_x32,   (float *)fft_test_x64,
  (float *)fft_test_x128,  (float *)fft_test_x256,  (float *)fft_test_x512,
  (float *)fft_test_x1024, (float *)fft_test_x2048, (float *)fft_test_x4096
}; 

typedef void (*fft_fn_t)(const float*, int32_t,
                         const float complex*, const float complex*, float complex*);
typedef void (*ifft_fn_t)(const float complex*, int32_t,
                          const float complex*, const float complex*, float*);

static void do_CPC_only_fft(fft_fn_t benchFunction,
                            const float *inputData, int32_t nPoints, float complex *outputData)
{
  measurement_start();
  benchFunction(inputData, nPoints, Wtwiddle1, Wtwiddle2, outputData);
  measurement_finish();
  measurement_print();
} 

static void do_CPC_only_ifft(ifft_fn_t benchFunction,
                             const float complex *inputData, int32_t nPoints, float *outputData)
{
  measurement_start();
  benchFunction(inputData, nPoints, Wtwiddle1, Wtwiddle2, outputData);
  measurement_finish();
  measurement_print();
} 

static void allocate_aligned_buffers(int nPoints)
{
  Input           = (float*)         memalign(nPoints*sizeof(float), nPoints*sizeof(float));
  Output          = (float complex*) memalign(sizeof(float complex),  nPoints*sizeof(float complex));
  Output_ASM      = (float complex*) memalign(sizeof(float complex),  nPoints*sizeof(float complex));
  Wtwiddle1       = (float complex*) memalign(sizeof(float complex),  (3*nPoints*sizeof(float complex))/8);
  Wtwiddle2       = (float complex*) memalign(sizeof(float complex),  (nPoints/2)*sizeof(float complex));
  IFFT_output     = (float*)         memalign(sizeof(float),          nPoints*sizeof(float));
  IFFT_output_ASM = (float*)         memalign(sizeof(float),          nPoints*sizeof(float));
} 

static void free_aligned_buffers()
{
  free(Input); free(Output); free(Output_ASM);
  free(Wtwiddle1); free(Wtwiddle2);
  free(IFFT_output); free(IFFT_output_ASM);
} 

static void init_inputs_and_twiddles(int nPoints, int log2N)
{
  qhdsp_fft_gen_twiddles_real_acf(Wtwiddle1, Wtwiddle2, nPoints, log2N); 
  float* src = inputTestDataPtrs[log2N - 1];
  for (int i = 0; i < nPoints; ++i) { Input[i] = src[i]; }
}

static void run_benchmark_for_size(int nPoints, int log2N)
{
  allocate_aligned_buffers(nPoints);
  init_inputs_and_twiddles(nPoints, log2N);

  printf("\n[BENCH] Real FFT size: %d\n", nPoints);
  printf("FFT C (CPC):\n");
  do_CPC_only_fft(r1dfft_f, Input, nPoints, Output);                             

#if __hexagon__
  printf("FFT ASM:\n");
  do_CPC_only_fft(qhdsp_acf_r1dfft_af, Input, nPoints, Output_ASM);              
#endif

  printf("\n[BENCH] Real IFFT size: %d\n", nPoints);
  printf("IFFT C (CPC):\n");
  do_CPC_only_ifft(r1difft_f, Output, nPoints, IFFT_output);                     

#if __hexagon__
  printf("IFFT ASM:\n");
  do_CPC_only_ifft(qhdsp_af_r1difft_acf, Output, nPoints, IFFT_output_ASM);      
#endif

  free_aligned_buffers();
}

int main(int argc, char const *argv[])
{
#if __hexagon__
  performance_high();
#endif
  for (int i = 1, n = 2; i <= 12; ++i, n <<= 1) {
    run_benchmark_for_size(n, i);
    printf("\n");
  }
#if __hexagon__
  performance_normal();
#endif
  return 0;
}
