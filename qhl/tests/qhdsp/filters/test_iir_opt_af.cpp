#if RUN_ON_HVX == 1
int main() { return 0; }
#else
// Auto-generated from test_bench_iir_opt_af.c: accuracy-only GTest wrapper
// Focus: verify C and ASM(optimized) IIR outputs against REF via SNR; no timing code.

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
static float biquad_filter_states_f_C[NUM_BIQUADS][4];
static float_a8_t biquad_filter_states_f_ASM[NUM_BIQUADS][4];

static double calculate_snr_f(float *REF, float *DUT, uint32_t nPoints)
{
    double err = 0.0, sig = 0.0;
    for (uint32_t i = 0; i < nPoints; ++i) {
        sig += REF[i] * REF[i];
        err += (REF[i] - DUT[i]) * (REF[i] - DUT[i]);
    }
    return 10 * qhmath_log10_f(sig / err);
}

TEST(IIR_Opt_AF, Accuracy_C_and_ASM)
{
    FILE *fp_in = NULL, *fp_ref = NULL;
    wav_header in_hdr, ref_hdr;
    uint32_t num_input_samples = 0;

    filter_coeffs_ptr_f = *iir_coeffs_2kHz_LP_f; // as in original source

#ifndef SIM_RUN
    strcpy(input_file_path, "/vendor/qhl/qhdsp/filters/test_data/inputs/White_noise_m6dBFs_2s_1ch_48000_float.wav");
    strcpy(ref_file_path,   "/vendor/qhl/qhdsp/filters/test_data/refs/White_noise_m6dBFs_2s_1ch_48000_float_IIR_LPF_2kHz_REF.wav");
#else
    strcpy(input_file_path, "../../tests/qhdsp/filters/test_data/inputs/White_noise_m6dBFs_2s_1ch_48000_float.wav");
    strcpy(ref_file_path,   "../../tests/qhdsp/filters/test_data/refs/White_noise_m6dBFs_2s_1ch_48000_float_IIR_LPF_2kHz_REF.wav");
#endif

    fp_in  = fopen(input_file_path, "rb");
    ASSERT_NE(fp_in, nullptr) << "Input file doesn't exist!";

    fp_ref = fopen(ref_file_path, "rb");
    ASSERT_NE(fp_ref, nullptr) << "Cannot open REF file!";

    fread(&in_hdr,  sizeof(in_hdr),  1, fp_in);
    fread(&ref_hdr, sizeof(ref_hdr), 1, fp_ref);

    num_input_samples = wav_header_get_num_samples(&in_hdr);
    ASSERT_EQ(in_hdr.audio_format, AUDIO_FMT_IEEE_Float_pt) << "Expected float WAV input";

    memset(biquad_filter_states_f_C,   0, (NUM_BIQUADS*4)*sizeof(float));
    memset(biquad_filter_states_f_ASM, 0, (NUM_BIQUADS*4)*sizeof(float));

    double min_snr_C   = 1000.0;
    double min_snr_ASM = 1000.0;

    for (uint32_t i = 0; i < num_input_samples / BLOCK_SIZE; ++i) {
        fread(&input_buff_f_C, in_hdr.bits_per_sample/8, BLOCK_SIZE, fp_in);
        memcpy((void*)&input_buff_f_ASM, (const void*)&input_buff_f_C, BLOCK_SIZE*sizeof(float));
        fread(&ref_buff_f, ref_hdr.bits_per_sample/8, BLOCK_SIZE, fp_ref);

        // C path (cascade NUM_BIQUADS second-order sections)
        iir2_typeI_cn(input_buff_f_C, output_buff_f_C, filter_coeffs_ptr_f,
                       *biquad_filter_states_f_C, BLOCK_SIZE);
        for (int j = 1; j < NUM_BIQUADS; ++j) 
		{
            iir2_typeI_cn(output_buff_f_C, output_buff_f_C, filter_coeffs_ptr_f + 5*j,
                           *biquad_filter_states_f_C + 4*j, BLOCK_SIZE);
        }

        // ASM/optimized path
        qhdsp_iir_af_opt(input_buff_f_ASM, output_buff_f_ASM, filter_coeffs_ptr_f,
                          *biquad_filter_states_f_ASM, BLOCK_SIZE);
        for (int j = 1; j < NUM_BIQUADS; ++j) 
		{
            qhdsp_iir_af_opt(output_buff_f_ASM, output_buff_f_ASM, filter_coeffs_ptr_f + 5*j,
                              *biquad_filter_states_f_ASM + 4*j, BLOCK_SIZE);
        }

        const double snr_c   = calculate_snr_f(ref_buff_f, output_buff_f_C,   BLOCK_SIZE);
        const double snr_asm = calculate_snr_f(ref_buff_f, output_buff_f_ASM, BLOCK_SIZE);
        if (snr_c   < min_snr_C)   min_snr_C   = snr_c;
        if (snr_asm < min_snr_ASM) min_snr_ASM = snr_asm;
    }

    fclose(fp_in);
    fclose(fp_ref);

    EXPECT_GT(min_snr_C,   0.0) << "Low SNR for C IIR chain (adjust threshold).";
    EXPECT_GT(min_snr_ASM, 0.0) << "Low SNR for ASM IIR chain (adjust threshold).";
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
