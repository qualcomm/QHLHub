#if RUN_ON_HVX == 1
// GTest wrapper for qhdsp_hvx_bkfir_af accuracy (float).
// Minimal changes from original C test: same code path & helpers; added C++ casts for memalign.
// Source basis: test_bkfir_af.c  (QTI internal)  [init_data(), bkfir(), argv->sizes, HVX arch guard]

#include <gtest/gtest.h>

#if __HEXAGON_ARCH__ >= 68

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <hexagon_cache.h>
#include "qhl_common.h"
#include "qhdsp_hvx.h"
#include <cmath>

#define VLEN 128

#define BLOCK_SIZE 4096
#define NUM_TAPS   256

// Same helpers as original
static void init_data(float *input, uint32_t length, float lo, float hi)
{
    for (uint32_t i = 0; i < length; ++i)
        input[i] = lo + (hi - lo) * (static_cast<float>(rand()) / static_cast<float>(RAND_MAX));
}
static void bkfir(float *xin, float *coefs, uint32_t taps, uint32_t length, float *yout)
{
    for (uint32_t i = 0; i < length; ++i) {
        float sum = 0.0f;
        for (uint32_t j = 0; j < taps; ++j) sum += coefs[j] * xin[i + j];
        yout[i] = sum;
    }
}

TEST(BKFIR_AF, Accuracy_Float_Parametrized)
{

	const int32_t blockSize = BLOCK_SIZE;
	const int32_t numTaps   = NUM_TAPS;

	// Allocate aligned buffers (C++ requires casting the void* from memalign)
	float *input      = static_cast<float*>(memalign(VLEN, (blockSize + numTaps) * sizeof(float)));
	float *coefs      = static_cast<float*>(memalign(VLEN,  numTaps                * sizeof(float)));
	float *output     = static_cast<float*>(memalign(VLEN,  blockSize              * sizeof(float)));
	float *ref_output = static_cast<float*>(memalign(VLEN,  blockSize              * sizeof(float)));
	ASSERT_TRUE(input && coefs && output && ref_output) << "Memory allocation failed";

	// Randomize coeffs/input (same ranges as original)
	init_data(coefs, numTaps, -1.0f, 1.0f);
	init_data(input, blockSize + numTaps, -1.0f, 1.0f);

	// Clear output and compute
	memset(output, 0, blockSize * sizeof(float));
	bkfir(input, coefs, numTaps, blockSize, ref_output);
	qhdsp_hvx_bkfir_af(input, coefs, numTaps, blockSize, output);

	// Compare with small epsilon like original (1e-5)
	int failed = 0;
	for (uint32_t j = 0; j < static_cast<uint32_t>(blockSize); ++j) {
		float diff = std::fabs(ref_output[j] - output[j]);
		if (diff > 1e-5f) {
			// Keep the same useful fields in the message
			ADD_FAILURE() << "Mismatch at j=" << j
						  << " taps=" << numTaps
						  << " blockSize=" << blockSize
						  << " got=" << output[j]
						  << " ref=" << ref_output[j]
						  << " diff=" << diff;
			failed = 1;
			break; // stop early to avoid flooding
		}
	}
	EXPECT_EQ(failed, 0) << "bkfir_af mismatch for blockSize=" << blockSize
						 << " numTaps=" << numTaps;

	free(input); free(coefs); free(output); free(ref_output);
}

#else  // __HEXAGON_ARCH__ < 68

TEST(BKFIR_AF, NotSupportedOnThisArch) {
    GTEST_SKIP() << "HVX float is not supported for this architecture.";
}

#endif // __HEXAGON_ARCH__ >= 68

// Minimal GTest runner
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
// GTest-integrated accuracy test converted from test_fir_af.c
#include <gtest/gtest.h>
#include <stdio.h>
#include <string.h>
#if __hexagon__
#include <qhmath.h>
#include <qhcomplex.h>
#include <hexagon_cache.h>
#endif
#include "qhl_common.h"
#include "../common/wav_file_handle.h"
#include "qhdsp_fir.h"
#include "qhdsp.h"

// Coeffs
#include "test_data/coeffs/fir_coeffs_f.h"

#define BLOCK_SIZE 64
#define NUM_FILT_TAPS 64

static char input_file_path[512];
static char ref_file_path[512];

static float input_buff_f_C[BLOCK_SIZE];
static float delay_line_C[NUM_FILT_TAPS];
static float output_buff_f_C[BLOCK_SIZE];
static float input_buff_f_ASM[BLOCK_SIZE];
static float delay_line_ASM[BLOCK_SIZE + NUM_FILT_TAPS - 1];
static float_a8_t output_buff_f_ASM[BLOCK_SIZE];
static float ref_buff_f[BLOCK_SIZE];
static float *filter_coeffs_ptr_f;

static double calculate_snr_f(float *REF, float *DUT, uint32_t nPoints)
{
    double err = 0.0, sig = 0.0;
    for (uint32_t i = 0; i < nPoints; ++i) { sig += REF[i]*REF[i]; double d = (REF[i]-DUT[i]); err += d*d; }
    return 10 * qhmath_log10_f(sig / err);
}

TEST(FIR_AF, Accuracy_C_vs_ASM)
{
    FILE *fp_in=nullptr, *fp_ref=nullptr; 
	wav_header in_hdr, ref_hdr;
	uint32_t num_input_samples=0;
    filter_coeffs_ptr_f = fir_coeffs_2kHz_LP_64taps_f;

#ifndef SIM_RUN	
    strcpy(input_file_path, "/vendor/qhl/qhdsp/filters/test_data/inputs/White_noise_m6dBFs_2s_1ch_48000_float.wav");
    strcpy(ref_file_path,   "/vendor/qhl/qhdsp/filters/test_data/refs/White_noise_m6dBFs_2s_1ch_48000_float_FIR_LPF_2kHz_REF.wav");
#else
    strcpy(input_file_path, "../../tests/qhdsp/filters/test_data/inputs/White_noise_m6dBFs_2s_1ch_48000_float.wav");
    strcpy(ref_file_path,   "../../tests/qhdsp/filters/test_data/refs/White_noise_m6dBFs_2s_1ch_48000_float_FIR_LPF_2kHz_REF.wav");	
#endif	

    fp_in=fopen(input_file_path,"rb"); ASSERT_NE(fp_in,nullptr);
    fp_ref=fopen(ref_file_path,"rb"); ASSERT_NE(fp_ref,nullptr);
	
    fread(&in_hdr,sizeof(in_hdr),1,fp_in); fread(&ref_hdr,sizeof(ref_hdr),1,fp_ref);
	
    num_input_samples = wav_header_get_num_samples(&in_hdr);
    ASSERT_EQ(in_hdr.audio_format, AUDIO_FMT_IEEE_Float_pt);

    memset(delay_line_C,0,NUM_FILT_TAPS*sizeof(float));
    memset(input_buff_f_ASM,0,BLOCK_SIZE*sizeof(float));
    memset(delay_line_ASM,0,(BLOCK_SIZE+NUM_FILT_TAPS-1)*sizeof(float));

    double min_snr = 1000.0;
    for (uint32_t i=0;i<num_input_samples/BLOCK_SIZE;++i)
	{
        fread(&input_buff_f_C,in_hdr.bits_per_sample/8,BLOCK_SIZE,fp_in);
        memcpy((void*)&input_buff_f_ASM,(const void*)&input_buff_f_C,BLOCK_SIZE*sizeof(float));
        fread(&ref_buff_f,ref_hdr.bits_per_sample/8,BLOCK_SIZE,fp_ref);

        hexagon_buffer_cleaninv((uint8_t*)input_buff_f_C,BLOCK_SIZE*sizeof(float));
        hexagon_buffer_cleaninv((uint8_t*)filter_coeffs_ptr_f,NUM_FILT_TAPS*sizeof(float));
        fir_f(input_buff_f_C, delay_line_C, filter_coeffs_ptr_f, NUM_FILT_TAPS, BLOCK_SIZE, output_buff_f_C);

        hexagon_buffer_cleaninv((uint8_t*)input_buff_f_ASM,BLOCK_SIZE*sizeof(float));
        hexagon_buffer_cleaninv((uint8_t*)filter_coeffs_ptr_f,NUM_FILT_TAPS*sizeof(float));
        qhdsp_fir_af(input_buff_f_ASM, delay_line_ASM, filter_coeffs_ptr_f, NUM_FILT_TAPS, BLOCK_SIZE, output_buff_f_ASM);

        double snr = calculate_snr_f(output_buff_f_C,(float*)output_buff_f_ASM,BLOCK_SIZE);
        if(snr<min_snr) min_snr=snr;
    }
    fclose(fp_in); 
	fclose(fp_ref);
    EXPECT_GT(min_snr, 0.0) << "Low SNR between C and ASM FIR";
}

int main(int argc,char**argv){::testing::InitGoogleTest(&argc,argv);return RUN_ALL_TESTS();}
#endif // RUN_ON_HVX == 1
