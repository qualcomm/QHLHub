#if RUN_ON_HVX == 1
int main() { return 0; }
#else
// GTest-integrated accuracy test converted from test_fir_opt_af.c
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
#include "test_data/coeffs/fir_coeffs_f.h"

#define BLOCK_SIZE 64
#define NUM_FILT_TAPS 64

static char input_file_path[512];
static char ref_file_path[512];

static float input_buff_f_C[BLOCK_SIZE];
static float delay_line_C[NUM_FILT_TAPS];
static float output_buff_f_C[BLOCK_SIZE];
static float input_buff_f_ASM[BLOCK_SIZE+NUM_FILT_TAPS-1];
static float_a8_t output_buff_f_ASM[BLOCK_SIZE];
static float ref_buff_f[BLOCK_SIZE];
static float *filter_coeffs_ptr_f;

static double calculate_snr_f(float *REF,float *DUT,uint32_t n)
{
	double e=0,s=0;
	for(uint32_t i=0;i<n;++i)
	{
		s+=REF[i]*REF[i];double d=REF[i]-DUT[i];e+=d*d;
	}
	return 10*qhmath_log10_f(s/e);
} 

TEST(FIR_Opt_AF, Accuracy_C_vs_ASM_Opt)
{
    FILE *fp_in=nullptr,*fp_ref=nullptr; 
	wav_header in_hdr,ref_hdr; 
	uint32_t N=0;
    
	filter_coeffs_ptr_f = fir_coeffs_2kHz_LP_64taps_f;
    
    //Since fir_coeffs_f.h header file has only coeffs for 64 taps, we need to populate coeffs buff on our own for greater sizes
    //User can also create arrays in fir_coeffs_f.h for the corresponding tap length
    if(NUM_FILT_TAPS > 64)
    {
            float* filter_coeffs_buff_f = static_cast<float *>(memalign(8, NUM_FILT_TAPS*sizeof(float)));
            int tap_iters = NUM_FILT_TAPS/64;
            int tap_leftovers = NUM_FILT_TAPS%64;
            for(int i=0; i<tap_iters; i++)
            {
                memcpy(filter_coeffs_buff_f+i*64, filter_coeffs_ptr_f, 64*sizeof(float));	
            }
            memcpy(filter_coeffs_buff_f+tap_iters*64, filter_coeffs_ptr_f, tap_leftovers*sizeof(float));
            filter_coeffs_ptr_f = filter_coeffs_buff_f;
    }
	
#ifndef SIM_RUN
    strcpy(input_file_path, "/vendor/qhl/qhdsp/filters/test_data/inputs/White_noise_m6dBFs_2s_1ch_48000_float.wav");
    strcpy(ref_file_path,   "/vendor/qhl/qhdsp/filters/test_data/refs/White_noise_m6dBFs_2s_1ch_48000_float_FIR_LPF_2kHz_REF.wav");
#else
    strcpy(input_file_path, "../../tests/qhdsp/filters/test_data/inputs/White_noise_m6dBFs_2s_1ch_48000_float.wav");
    strcpy(ref_file_path,   "../../tests/qhdsp/filters/test_data/refs/White_noise_m6dBFs_2s_1ch_48000_float_FIR_LPF_2kHz_REF.wav");
#endif

    fp_in=fopen(input_file_path,"rb"); 
	ASSERT_NE(fp_in,nullptr); 
	fp_ref=fopen(ref_file_path,"rb"); 
	ASSERT_NE(fp_ref,nullptr);
    
	fread(&in_hdr,sizeof(in_hdr),1,fp_in); 
	fread(&ref_hdr,sizeof(ref_hdr),1,fp_ref); 
	
	N=wav_header_get_num_samples(&in_hdr);
    ASSERT_EQ(in_hdr.audio_format, AUDIO_FMT_IEEE_Float_pt);
    
	memset(delay_line_C,0,NUM_FILT_TAPS*sizeof(float)); memset(input_buff_f_ASM,0,(BLOCK_SIZE+NUM_FILT_TAPS-1)*sizeof(float));
    
	double min_snr=1000.0; 
	for(uint32_t i=0;i<N/BLOCK_SIZE;++i)
	{
        fread(&input_buff_f_C,in_hdr.bits_per_sample/8,BLOCK_SIZE,fp_in);
        memcpy((void*)&input_buff_f_ASM[NUM_FILT_TAPS-1],(const void*)&input_buff_f_C,BLOCK_SIZE*sizeof(float));
        fread(&ref_buff_f,ref_hdr.bits_per_sample/8,BLOCK_SIZE,fp_ref);

        hexagon_buffer_cleaninv((uint8_t*)input_buff_f_C,BLOCK_SIZE*sizeof(float));
        hexagon_buffer_cleaninv((uint8_t*)filter_coeffs_ptr_f,NUM_FILT_TAPS*sizeof(float));
        fir_f(input_buff_f_C, delay_line_C, filter_coeffs_ptr_f, NUM_FILT_TAPS, BLOCK_SIZE, output_buff_f_C);

        hexagon_buffer_cleaninv((uint8_t*)input_buff_f_ASM,(BLOCK_SIZE+NUM_FILT_TAPS-1)*sizeof(float));
        hexagon_buffer_cleaninv((uint8_t*)filter_coeffs_ptr_f,NUM_FILT_TAPS*sizeof(float));
        qhdsp_fir_af_asm_opt(input_buff_f_ASM, filter_coeffs_ptr_f, output_buff_f_ASM, NUM_FILT_TAPS, BLOCK_SIZE);

        double snr = calculate_snr_f(output_buff_f_C,(float*)output_buff_f_ASM,BLOCK_SIZE); 
		if(snr<min_snr) min_snr=snr;
    }
    fclose(fp_in); 
	fclose(fp_ref);
    
	EXPECT_GT(min_snr, 0.0) << "Low SNR between C and ASM-Opt FIR";
}

int main(int argc,char**argv){::testing::InitGoogleTest(&argc,argv);return RUN_ALL_TESTS();}
#endif // RUN_ON_HVX == 1
