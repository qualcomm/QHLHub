#if RUN_ON_HVX == 1
int main() { return 0; }
#else
// Auto-generated from test_bench_iirinterp_af.c: accuracy-only GTest wrapper
#include <gtest/gtest.h>
#include <stdio.h>
#include <string.h>
#include "qhmath.h"
#include "qhl_common.h"
#include "../common/wav_file_handle.h"
#include "qhdsp.h"

// Suppress narrowing warnings that may arise from coeff headers when compiling as C++
#if defined(__clang__)
  #pragma clang diagnostic push
  #pragma clang diagnostic ignored "-Wc++11-narrowing"
#elif defined(__GNUC__)
  #pragma GCC diagnostic push
  #pragma GCC diagnostic ignored "-Wnarrowing"
#endif
#include "test_data/coeffs/iir_coeffs_interp_f.h"
#if defined(__clang__)
  #pragma clang diagnostic pop
#elif defined(__GNUC__)
  #pragma GCC diagnostic pop
#endif

#define BLOCK_SIZE 64
#define NUM_BIQUADS 5
#define INTERPOLATION_FACTOR 2

static char input_file_path[512];
static char ref_file_path[512];

static float input_buff_f[BLOCK_SIZE];
static float output_buff_f[BLOCK_SIZE * INTERPOLATION_FACTOR];
static float ref_buff_f[BLOCK_SIZE * INTERPOLATION_FACTOR];
static float *filter_coeffs_ptr_f;
static float_a8_t biquad_filter_states_f[NUM_BIQUADS][2];

static double calculate_snr_f(float *REF, float *DUT, unsigned int nPoints)
{
    double err = 0.0, sig = 0.0;
    for (unsigned int i = 0; i < nPoints; ++i) {
        sig += REF[i] * REF[i];
        err += (REF[i] - DUT[i]) * (REF[i] - DUT[i]);
    }
    return 10 * qhmath_log10_f(sig / err);
}

TEST(IIRInterpAF, Accuracy)
{
    FILE *fp_in = NULL, *fp_ref = NULL;
    wav_header in_hdr, ref_hdr;
    unsigned int num_input_samples = 0;

    filter_coeffs_ptr_f = *iir_coeffs_24kHz_LP_f; // original default

#ifndef SIM_RUN    
    strcpy(input_file_path, "/vendor/qhl/qhdsp/interpolation/test_data/inputs/sine_multitone_1s_1ch_48000_float.wav");
    strcpy(ref_file_path,   "/vendor/qhl/qhdsp/interpolation/test_data/refs/sine_multitone_1s_1ch_96000_float_IIR_interp_REF.wav");
#else
    strcpy(input_file_path, "../../tests/qhdsp/interpolation/test_data/inputs/sine_multitone_1s_1ch_48000_float.wav");
    strcpy(ref_file_path,   "../../tests/qhdsp/interpolation/test_data/refs/sine_multitone_1s_1ch_96000_float_IIR_interp_REF.wav");
#endif

    fp_in = fopen(input_file_path, "rb");
    ASSERT_NE(fp_in, nullptr) << "Input file doesn't exist!";

    fp_ref = fopen(ref_file_path, "rb");
    ASSERT_NE(fp_ref, nullptr) << "Cannot open REF file!";

    fread(&in_hdr,  sizeof(in_hdr),  1, fp_in);
    fread(&ref_hdr, sizeof(ref_hdr), 1, fp_ref);

    num_input_samples = wav_header_get_num_samples(&in_hdr);
    ASSERT_EQ(in_hdr.audio_format, AUDIO_FMT_IEEE_Float_pt) << "Expected float WAV input";

    memset(biquad_filter_states_f, 0, (NUM_BIQUADS*2)*sizeof(float));

    double min_snr = 1e9;

    for (unsigned int i = 0; i < num_input_samples / BLOCK_SIZE; ++i) {
        fread(&input_buff_f, in_hdr.bits_per_sample/8, BLOCK_SIZE, fp_in);
        fread(&ref_buff_f,   ref_hdr.bits_per_sample/8, BLOCK_SIZE*INTERPOLATION_FACTOR, fp_ref);

        qhdsp_iirinterp_af(input_buff_f, filter_coeffs_ptr_f, *biquad_filter_states_f,
                           NUM_BIQUADS, BLOCK_SIZE, INTERPOLATION_FACTOR, output_buff_f);

        const double snr = calculate_snr_f(ref_buff_f, output_buff_f, BLOCK_SIZE*INTERPOLATION_FACTOR);
        if (snr < min_snr) min_snr = snr;
    }

    fclose(fp_in);
    fclose(fp_ref);

    EXPECT_GT(min_snr, 80.0) << "Low SNR for float IIR interpolator (adjust threshold).";
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
