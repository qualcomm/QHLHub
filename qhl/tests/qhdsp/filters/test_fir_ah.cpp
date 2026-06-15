#if RUN_ON_HVX == 1
// GTest wrapper for qhdsp_hvx_bkfir_ah accuracy (int16).
// Minimal changes from original C test: same headers, ranges, helper bkfir(), macros.
// Source basis: test_bkfir_ah.c (QTI internal).  (Preserves INIT_INPUT_INT16, alignment, loops.)
#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <hexagon_types.h>
#include "qhdsp_hvx.h"
#include "qhl_common.h"

// If ARR_LEN is not provided by headers, define it here (kept at 4096 to match the aw test style).
#ifndef ARR_LEN
#define ARR_LEN 4096
#endif

// Same ranges and buffers as the original C test (int16)
static range_int16_t ranges0[] = {
    { -1000, -100 },
    {  -100,  100 },
    {   100, 1000 }
};
#define MAX_TAPS_SIZE (1024)
#define RANGE_CNT0 (sizeof(ranges0)/sizeof(*ranges0))

// 128B-aligned buffers (as in the original)
static int16_t __attribute__((aligned(128))) input [ARR_LEN + MAX_TAPS_SIZE];
static int16_t __attribute__((aligned(128))) coeffs[MAX_TAPS_SIZE];
static int16_t __attribute__((aligned(128))) output[ARR_LEN];
static int16_t ref_output[ARR_LEN];

// Original reference implementation (kept verbatim)
#define mult_r(x, y) Q6_R_asrh_R(Q6_R_mpy_RlRl_s1_rnd_sat(x, y))
static void bkfir(int16_t *xin, int16_t *coefs, uint32_t taps, uint32_t length, int16_t *yout)
{
    for (uint32_t i = 0; i < length; ++i) {
        int32_t sum = 0;
        for (uint32_t j = 0; j < taps; ++j) {
            sum += coefs[j] * xin[i + j];
        }
        yout[i] = Q6_R_sath_R(Q6_P_asr_PR(sum, 15));
    }
}

TEST(BKFIR_AH, Accuracy_Int16_AllTapBlocks)
{
    // Match the original initialization
    INIT_INPUT_INT16(input,  ARR_LEN + MAX_TAPS_SIZE, ranges0, RANGE_CNT0, RAND_MAX);
    INIT_INPUT_INT16(coeffs, ARR_LEN,                 ranges0, RANGE_CNT0, RAND_MAX);

    const uint32_t out_len = ARR_LEN - 32 + 1; // same truncation as in original
    uint32_t pass = 0, fail = 0;

    for (uint32_t taps = 64; taps <= MAX_TAPS_SIZE; taps += 64) {
        int32_t failed = 0;
        memset(output, 0, sizeof(output));

        // Reference and DUT (sizes exactly like the C harness)
        bkfir(input, coeffs, taps, out_len, ref_output);
        qhdsp_hvx_bkfir_ah(input, coeffs, taps, out_len, output);

        // Element-wise exact match (int16)
        for (uint32_t j = 0; j < out_len; ++j) {
            if (ref_output[j] != output[j]) {
                failed = 1;
                // Keep the same helpful fields in the message
                ADD_FAILURE() << "Mismatch at j=" << j
                              << " taps=" << taps
                              << " out_len=" << out_len
                              << " got=" << output[j]
                              << " ref=" << ref_output[j]
                              << " input[j]=" << input[j];
                break; // stop early for this taps value to avoid flooding
            }
        }

        fail += failed;
        pass += !failed;
    }

    // Final assertion summary (equivalent to PASSED/FAILED print)
    EXPECT_EQ(fail, 0u) << "Some tap configurations failed. Passed=" << pass << " Failed=" << fail;
}

// Minimal GTest runner
int main(int argc, char** argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
// GTest-integrated accuracy test converted from test_fir_ah.c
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

// Suppress C++ narrowing warnings from fixed-point coeff headers
#if defined(__clang__)
  #pragma clang diagnostic push
  #pragma clang diagnostic ignored "-Wc++11-narrowing"
#elif defined(__GNUC__)
  #pragma GCC diagnostic push
  #pragma GCC diagnostic ignored "-Wnarrowing"
#endif
#include "test_data/coeffs/fir_coeffs_f.h"
#include "test_data/coeffs/fir_coeffs_h.h"
#if defined(__clang__)
  #pragma clang diagnostic pop
#elif defined(__GNUC__)
  #pragma GCC diagnostic pop
#endif

#define BLOCK_SIZE 64
#define NUM_FILT_TAPS 64

static char input_file_path[512];
static char ref_file_path[512];

static int16_t    input_buff_h_C[BLOCK_SIZE + NUM_FILT_TAPS - 1];
static int16_a8_t input_buff_h_ASM[BLOCK_SIZE + NUM_FILT_TAPS - 1];
static int16_t    output_buff_h_C[BLOCK_SIZE];
static int16_a8_t output_buff_h_ASM[BLOCK_SIZE];
static int16_t    ref_buff_h[BLOCK_SIZE];
static int16_t   *filter_coeffs_ptr_h;
static int16_a8_t filter_coeffs_h[NUM_FILT_TAPS];

static double calculate_snr_h(int16_t *REF, int16_t *DUT, uint32_t nPoints)
{
    int16_t max_err = 0; 
	for(uint32_t i=0;i<nPoints;++i)
	{
		int16_t d = qhmath_abs_h(REF[i]-DUT[i]); 
		if(d>max_err) max_err=d;
	}
    if(max_err!=0) return (double)((float)96.0 - (float)6.0 * ((qhmath_log2_f((float)max_err)) + (float)1.0));
    return (double)96.0;
}

TEST(FIR_AH, Accuracy_C_and_ASM)
{
    FILE *fp_in=nullptr,*fp_ref=nullptr; 
	wav_header in_hdr,ref_hdr; 
	uint32_t N=0;
    
	filter_coeffs_ptr_h = fir_coeffs_2kHz_LP_64taps_h; 
	memcpy((void*)filter_coeffs_h,(const void*)filter_coeffs_ptr_h, NUM_FILT_TAPS*sizeof(int16_t));

#ifndef SIM_RUN
    strcpy(input_file_path, "/vendor/qhl/qhdsp/filters/test_data/inputs/White_noise_m6dBFs_2s_1ch_48000_16bPCM.wav");
    strcpy(ref_file_path,   "/vendor/qhl/qhdsp/filters/test_data/refs/White_noise_m6dBFs_2s_1ch_48000_16bPCM_FIR_LPF_2kHz_REF.wav");
#else
    strcpy(input_file_path, "../../tests/qhdsp/filters/test_data/inputs/White_noise_m6dBFs_2s_1ch_48000_16bPCM.wav");
    strcpy(ref_file_path,   "../../tests/qhdsp/filters/test_data/refs/White_noise_m6dBFs_2s_1ch_48000_16bPCM_FIR_LPF_2kHz_REF.wav");
#endif

    fp_in=fopen(input_file_path,"rb"); 
	ASSERT_NE(fp_in,nullptr);
    fp_ref=fopen(ref_file_path,"rb"); 
	ASSERT_NE(fp_ref,nullptr);
    fread(&in_hdr,sizeof(in_hdr),1,fp_in); 
	fread(&ref_hdr,sizeof(ref_hdr),1,fp_ref); 
	
	N=wav_header_get_num_samples(&in_hdr);
    ASSERT_EQ(in_hdr.audio_format, AUDIO_FMT_Uncompressed_PCM); ASSERT_EQ(in_hdr.bits_per_sample, 16);

    memset(input_buff_h_C,0,(BLOCK_SIZE+NUM_FILT_TAPS)*sizeof(int16_t));
    memset(input_buff_h_ASM,0,(BLOCK_SIZE+NUM_FILT_TAPS)*sizeof(int16_t));

    double min_snr_C=1000.0, min_snr_ASM=1000.0;
    for(uint32_t i=0;i<N/BLOCK_SIZE;++i)
	{
        fread(&input_buff_h_C[NUM_FILT_TAPS-1], in_hdr.bits_per_sample/8, BLOCK_SIZE, fp_in);
        memcpy((void*)&input_buff_h_ASM[NUM_FILT_TAPS-1], (const void*)&input_buff_h_C[NUM_FILT_TAPS-1], BLOCK_SIZE*sizeof(int16_t));
        fread(&ref_buff_h, ref_hdr.bits_per_sample/8, BLOCK_SIZE, fp_ref);
        hexagon_buffer_cleaninv((uint8_t*)input_buff_h_C,BLOCK_SIZE*sizeof(int16_t));
        hexagon_buffer_cleaninv((uint8_t*)filter_coeffs_h,NUM_FILT_TAPS*sizeof(int16_t));
        fir_h(input_buff_h_C, filter_coeffs_h, NUM_FILT_TAPS, BLOCK_SIZE, output_buff_h_C);

        double snrC = calculate_snr_h(ref_buff_h, output_buff_h_C, BLOCK_SIZE); 
		if(snrC<min_snr_C) min_snr_C=snrC;

        hexagon_buffer_cleaninv((uint8_t*)input_buff_h_ASM,BLOCK_SIZE*sizeof(int16_t));
        hexagon_buffer_cleaninv((uint8_t*)filter_coeffs_h,NUM_FILT_TAPS*sizeof(int16_t));
        qhdsp_fir_ah(input_buff_h_ASM, filter_coeffs_h, NUM_FILT_TAPS, BLOCK_SIZE, output_buff_h_ASM);

        double snrASM = calculate_snr_h(ref_buff_h, (int16_t*)output_buff_h_ASM, BLOCK_SIZE); 
		if(snrASM<min_snr_ASM) min_snr_ASM=snrASM;
    }
    fclose(fp_in); 
	fclose(fp_ref);
    
	EXPECT_GT(min_snr_C,   0.0) << "Low SNR for C fixed-point FIR";
    EXPECT_GT(min_snr_ASM, 0.0) << "Low SNR for ASM fixed-point FIR";
}

int main(int argc,char**argv){::testing::InitGoogleTest(&argc,argv);return RUN_ALL_TESTS();}
#endif // RUN_ON_HVX == 1
