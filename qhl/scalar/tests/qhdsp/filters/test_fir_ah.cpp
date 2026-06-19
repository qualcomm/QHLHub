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
    strcpy(input_file_path, "../scalar/tests/qhdsp/filters/test_data/inputs/White_noise_m6dBFs_2s_1ch_48000_16bPCM.wav");
    strcpy(ref_file_path,   "../scalar/tests/qhdsp/filters/test_data/refs/White_noise_m6dBFs_2s_1ch_48000_16bPCM_FIR_LPF_2kHz_REF.wav");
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
