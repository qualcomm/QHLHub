//=============================================================================
// @file
//  bench_fft_complex_af.cpp
// @brief
//  Benchmark-only GoogleTest harness for complex 2^N FFT/IFFT.
//  Reports CPC/performance via measurement_*;
//  Flow per size N = 2..4096: FFT C, FFT ASM (hexagon), IFFT C, IFFT ASM (hexagon)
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
#include "test_data/fft_complex_test_data.h"
#include "qhdsp_fft_complex.h"
#include "qhdsp_ifft_complex.h"
#include "qhdsp_common.h"
#include "qhl_common.h"

// ---- Globals ----
static float complex *Input;
static float complex *Output;
static float complex *Output_ASM;
static float complex *Wtwiddles;
static float complex *IFFT_output;
static float complex *IFFT_output_ASM;

static float complex* inputTestDataPtrs[] = {
  (float complex*)fft_complex_test_x2,
  (float complex*)fft_complex_test_x4,
  (float complex*)fft_complex_test_x8,
  (float complex*)fft_complex_test_x16,
  (float complex*)fft_complex_test_x32,
  (float complex*)fft_complex_test_x64,
  (float complex*)fft_complex_test_x128,
  (float complex*)fft_complex_test_x256,
  (float complex*)fft_complex_test_x512,
  (float complex*)fft_complex_test_x1024,
  (float complex*)fft_complex_test_x2048,
  (float complex*)fft_complex_test_x4096
};

static void init_inputs_and_twiddles(int nPoints, int log2N)
{
	// Generate twiddles and copy input
	qhdsp_fft_gen_twiddles_complex_acf(Wtwiddles, nPoints, log2N);
	float complex* src = inputTestDataPtrs[log2N - 1];
	for (int i = 0; i < nPoints; ++i) 
	{
		Input[i] = src[i]; 
	}
}

// Kernel signatures
typedef void (*fft_fn_t)(const float complex*, int32_t,
                         const float complex*, float complex*);

// Benchmark wrapper: CPC only (no SNR)
static void do_CPC_only(fft_fn_t benchFunction,
                        const float complex *inputData,
                        int32_t nPoints,
                        float complex *outputData)
{
  measurement_start();
  benchFunction(inputData, nPoints, Wtwiddles, outputData);
  measurement_finish();
  measurement_print();
}

static void allocate_aligned_buffers(int nPoints)
{
  Input            = (float complex*)memalign(nPoints * sizeof(float complex), nPoints * sizeof(float complex));
  Output           = (float complex*)memalign(nPoints * sizeof(float complex), nPoints * sizeof(float complex));
  Output_ASM       = (float complex*)memalign(sizeof(float complex), nPoints * sizeof(float complex));
  Wtwiddles        = (float complex*)memalign(sizeof(float complex), (3 * nPoints * sizeof(float complex)) / 4);
  IFFT_output      = (float complex*)memalign(sizeof(float complex), nPoints * sizeof(float complex));
  IFFT_output_ASM  = (float complex*)memalign(sizeof(float complex), nPoints * sizeof(float complex));
}

static void free_aligned_buffers()
{
  free(Input);
  free(Output);
  free(Output_ASM);
  free(Wtwiddles);
  free(IFFT_output);
  free(IFFT_output_ASM);
}

// Helper to run accuracy for one size (C then ASM, FFT then IFFT)
static void run_benchmark_for_size(int32_t nPoints, int32_t log2N)
{
	allocate_aligned_buffers(nPoints);
	init_inputs_and_twiddles(nPoints, log2N);
	
	// ---------- FFT section ----------
	printf("\n[BENCH] FFT size: %d\n", nPoints);
	
	// FFT C
	printf("FFT C (CPC):\n");
#if __hexagon__	
	do_CPC_only(c1dfft_f, Input, nPoints, Output);
#endif	

    // FFT ASM
    printf("FFT ASM:\n");
#if __hexagon__
	do_CPC_only(qhdsp_c1dfft_acf, Input, nPoints, Output_ASM);
#endif

	// ---------- FFT section ----------
	printf("\n[BENCH] IFFT size: %d\n", nPoints);
	
	printf("IFFT ASM:\n");
#if __hexagon__	
	do_CPC_only(c1difft_f, Output, nPoints, IFFT_output);
#endif	

    // FFT ASM
    printf("IFFT ASM:\n");
#if __hexagon__
	do_CPC_only(qhdsp_c1difft_acf, Output, nPoints, IFFT_output_ASM);
#endif

  free_aligned_buffers();
}

int main(int argc, char const *argv[])
{
    int iWindow = 4;
#if __hexagon__
    performance_high();
#endif
    for(int i=2; i<=12; i++)
    {
        run_benchmark_for_size(iWindow, i);
        iWindow *= 2;       // (int)(pow(2,i))
        printf("\n");
    }
#if __hexagon__
    performance_normal();
#endif
    return 0;
}
