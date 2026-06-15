#if RUN_ON_HVX == 1
int main() { return 0; }
#else
// GTest-integrated accuracy test converted from test_iir_af.c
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
#include "qhdsp_iir.h"
#include "qhdsp.h"
#include "test_data/coeffs/iir_coeffs_f.h"

#define BLOCK_SIZE 64
#define NUM_BIQUADS 5

static char input_file_path[512];
static char ref_file_path[512];

static float input_buff_f_C[BLOCK_SIZE];
static float input_buff_f_ASM[BLOCK_SIZE];
static float output_buff_f_C[BLOCK_SIZE];
static float output_buff_f_ASM[BLOCK_SIZE];
static float ref_buff_f[BLOCK_SIZE];
static float *filter_coeffs_ptr_f;
static float biquad_filter_states_f_C[NUM_BIQUADS][2];
static float_a8_t biquad_filter_states_f_ASM[NUM_BIQUADS][2];

static double calculate_snr_f(float *REF, float *DUT, uint32_t nPoints)
{ 
	double err=0.0, sig=0.0; 
	for(uint32_t i=0;i<nPoints;++i)
	{
		sig+=REF[i]*REF[i]; 
		double d=REF[i]-DUT[i]; err+=d*d;
	} 
	return 10*qhmath_log10_f(sig/err);
} 

TEST(IIR_AF, Accuracy_C_and_ASM)
{
    FILE *fp_in=nullptr, *fp_ref=nullptr; wav_header in_hdr, ref_hdr; 
	
	uint32_t N=0;
    
	filter_coeffs_ptr_f = *iir_coeffs_2kHz_LP_f; // default as in source
	
#ifndef SIM_RUN	
    strcpy(input_file_path, "/vendor/qhl/qhdsp/filters/test_data/inputs/White_noise_m6dBFs_2s_1ch_48000_float.wav");
    strcpy(ref_file_path,   "/vendor/qhl/qhdsp/filters/test_data/refs/White_noise_m6dBFs_2s_1ch_48000_float_IIR_LPF_2kHz_REF.wav");
#else
    strcpy(input_file_path, "../../tests/qhdsp/filters/test_data/inputs/White_noise_m6dBFs_2s_1ch_48000_float.wav");
    strcpy(ref_file_path,   "../../tests/qhdsp/filters/test_data/refs/White_noise_m6dBFs_2s_1ch_48000_float_IIR_LPF_2kHz_REF.wav");
#endif

    fp_in=fopen(input_file_path,"rb"); 
	ASSERT_NE(fp_in,nullptr) << "Input file doesn't exist!";
    
	fp_ref=fopen(ref_file_path,"rb"); 
	ASSERT_NE(fp_ref,nullptr) << "Cannot open REF file!";
    
	fread(&in_hdr,sizeof(in_hdr),1,fp_in); 
	fread(&ref_hdr,sizeof(ref_hdr),1,fp_ref);

	N = wav_header_get_num_samples(&in_hdr);
    ASSERT_EQ(in_hdr.audio_format, AUDIO_FMT_IEEE_Float_pt);

    memset(biquad_filter_states_f_C,0,(NUM_BIQUADS*2)*sizeof(float));
    memset(biquad_filter_states_f_ASM,0,(NUM_BIQUADS*2)*sizeof(float));

    double min_snr_C=1000.0, min_snr_ASM=1000.0;
    for(uint32_t i=0;i<N/BLOCK_SIZE;++i)
	{
        fread(&input_buff_f_C, in_hdr.bits_per_sample/8, BLOCK_SIZE, fp_in);
        memcpy((void*)&input_buff_f_ASM,(const void*)&input_buff_f_C,BLOCK_SIZE*sizeof(float));
        fread(&ref_buff_f, ref_hdr.bits_per_sample/8, BLOCK_SIZE, fp_ref);

        hexagon_buffer_cleaninv((uint8_t*)input_buff_f_C, BLOCK_SIZE*sizeof(float));
        iir_f(input_buff_f_C, filter_coeffs_ptr_f, *biquad_filter_states_f_C, NUM_BIQUADS, BLOCK_SIZE, output_buff_f_C);
        double snrC = calculate_snr_f(ref_buff_f, output_buff_f_C, BLOCK_SIZE); 
		if(snrC<min_snr_C) min_snr_C=snrC;

        hexagon_buffer_cleaninv((uint8_t*)input_buff_f_ASM, BLOCK_SIZE*sizeof(float));
        qhdsp_iir_af(input_buff_f_ASM, filter_coeffs_ptr_f, *biquad_filter_states_f_ASM, NUM_BIQUADS, BLOCK_SIZE, output_buff_f_ASM);
        double snrASM = calculate_snr_f(ref_buff_f, output_buff_f_ASM, BLOCK_SIZE); 
		if(snrASM<min_snr_ASM) min_snr_ASM=snrASM;
    }
    fclose(fp_in); 
	fclose(fp_ref);
    EXPECT_GT(min_snr_C,  0.0) << "Low SNR for C IIR";
    EXPECT_GT(min_snr_ASM,0.0) << "Low SNR for ASM IIR";
}

int main(int argc,char**argv){::testing::InitGoogleTest(&argc,argv);return RUN_ALL_TESTS();}
#endif // RUN_ON_HVX == 1
