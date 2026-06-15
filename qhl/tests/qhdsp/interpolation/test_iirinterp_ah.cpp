#if RUN_ON_HVX == 1
int main() { return 0; }
#else
// Auto-generated from test_bench_iirinterp_ah.c: accuracy-only GTest wrapper
#include <gtest/gtest.h>
#include <stdio.h>
#include <string.h>
#include "qhmath.h"
#include "qhl_common.h"
#include "../common/wav_file_handle.h"
#include "qhdsp.h"

#if defined(__clang__)
  #pragma clang diagnostic push
  #pragma clang diagnostic ignored "-Wc++11-narrowing"
#elif defined(__GNUC__)
  #pragma GCC diagnostic push
  #pragma GCC diagnostic ignored "-Wnarrowing"
#endif
#include "test_data/coeffs/iir_coeffs_interp_h.h"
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

static int16_t input_buff_h[BLOCK_SIZE];
static int16_t output_buff_h[BLOCK_SIZE * INTERPOLATION_FACTOR];
static int16_t ref_buff_h[BLOCK_SIZE * INTERPOLATION_FACTOR];
static int16_t *filter_coeffs_ptr_h;
static int64_t biquad_filter_states_h[NUM_BIQUADS][2];

static double calculate_snr_h(int16_t *REF, int16_t *DUT, unsigned int nPoints)
{
    int16_t max_err = 0;
    for (unsigned int i = 0; i < nPoints; ++i) {
        int16_t e = qhmath_abs_h(REF[i] - DUT[i]);
        if (e > max_err) max_err = e;
    }
    if (max_err != 0) {
        return (double)((float)96.0 - (float)6.0 * ( (qhmath_log2_f((float)max_err)) + (float)1.0));
    } else {
        return (double)96.0; // 6 dB/bit, 16-bit max
    }
}

TEST(IIRInterpAH, Accuracy)
{
    FILE *fp_in = NULL, *fp_ref = NULL;
    wav_header in_hdr, ref_hdr;
    unsigned int num_input_samples = 0;

    filter_coeffs_ptr_h = *iir_coeffs_24kHz_LP_h; // original default

#ifndef SIM_RUN    
    strcpy(input_file_path, "/vendor/qhl/qhdsp/interpolation/test_data/inputs/sine_multitone_1s_1ch_48000_16bPCM.wav");
    strcpy(ref_file_path,   "/vendor/qhl/qhdsp/interpolation/test_data/refs/sine_multitone_1s_1ch_96000_16bPCM_IIR_interp_REF.wav");
#else
    strcpy(input_file_path, "../../tests/qhdsp/interpolation/test_data/inputs/sine_multitone_1s_1ch_48000_16bPCM.wav");
    strcpy(ref_file_path,   "../../tests/qhdsp/interpolation/test_data/refs/sine_multitone_1s_1ch_96000_16bPCM_IIR_interp_REF.wav");
#endif

    fp_in = fopen(input_file_path, "rb");
    ASSERT_NE(fp_in, nullptr) << "Input file doesn't exist!";

    fp_ref = fopen(ref_file_path, "rb");
    ASSERT_NE(fp_ref, nullptr) << "Cannot open REF file!";

    fread(&in_hdr,  sizeof(in_hdr),  1, fp_in);
    fread(&ref_hdr, sizeof(ref_hdr), 1, fp_ref);

    num_input_samples = wav_header_get_num_samples(&in_hdr);
    ASSERT_EQ(in_hdr.audio_format, AUDIO_FMT_Uncompressed_PCM) << "Expected PCM WAV input";
    ASSERT_EQ(in_hdr.bits_per_sample, 16) << "Expected 16-bit PCM";

    memset(biquad_filter_states_h, 0, (NUM_BIQUADS*2)*sizeof(int64_t));

    double min_snr = 1e9;

    for (unsigned int i = 0; i < num_input_samples / BLOCK_SIZE; ++i) {
        fread(&input_buff_h, in_hdr.bits_per_sample/8, BLOCK_SIZE, fp_in);
        fread(&ref_buff_h,   ref_hdr.bits_per_sample/8, BLOCK_SIZE*INTERPOLATION_FACTOR, fp_ref);

        qhdsp_iirinterp_ah(input_buff_h, filter_coeffs_ptr_h, *biquad_filter_states_h,
                           NUM_BIQUADS, BLOCK_SIZE, INTERPOLATION_FACTOR, output_buff_h);

        const double snr = calculate_snr_h(ref_buff_h, output_buff_h, BLOCK_SIZE*INTERPOLATION_FACTOR);
        if (snr < min_snr) min_snr = snr;
    }

    fclose(fp_in);
    fclose(fp_ref);

    EXPECT_GT(min_snr, 80.0) << "Low SNR for fixed-point IIR interpolator (adjust threshold).";
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
