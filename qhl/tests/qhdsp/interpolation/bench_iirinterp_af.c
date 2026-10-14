// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//
// Auto-generated from test_bench_iirinterp_af.c: benchmark-only split, macro-free
#include <stdio.h>
#include <string.h>
#include "qhl_common.h"
#include "../common/wav_file_handle.h"
#if (RUN_ON_HVX != 1)
    #include "qhdsp.h"
    #include "qhmath.h"
#endif
#include "test_data/coeffs/iir_coeffs_interp_f.h"

//#define NR_OF_ITERATIONS 10000
#define BLOCK_SIZE 64
#define NUM_BIQUADS 5
#define INTERPOLATION_FACTOR 2
#if (RUN_ON_HVX == 1)
    #define float_a8_t __attribute__ ((__aligned__(8))) float      /**< 8-byte aligned float */
#endif

static char input_file_path[512];
static char ref_file_path[512];

static float input_buff_f[BLOCK_SIZE];
static float output_buff_f[BLOCK_SIZE * INTERPOLATION_FACTOR];
static float *filter_coeffs_ptr_f;
static float_a8_t biquad_filter_states_f[NUM_BIQUADS][2];

static int32_t qhl_iirinterp_af(float *in_samples, float *coefs, float *states,
                                 uint32_t num_biquads, uint32_t length, uint32_t r,
                                 float *out_samples)
{
    #if (RUN_ON_HVX == 1)
        return 0;
    #else
        return qhdsp_iirinterp_af(in_samples, coefs, states, num_biquads, length, r, out_samples);
    #endif
}

int main(void)
{
    #if (RUN_ON_HVX == 1)
        printf("Not supported for vector\n");
        return 0;
    #endif

    FILE *fp_in = NULL, *fp_dut = NULL;
    wav_header in_hdr, dut_hdr;
    unsigned int num_input_samples = 0;
    unsigned short dut_fmt = 0;
    double cpc, cpm, uspc, uspm;

    performance_high();

    filter_coeffs_ptr_f = *iir_coeffs_24kHz_LP_f;

#ifndef SIM_RUN
    strcpy(input_file_path, "/vendor/qhl/qhdsp/interpolation/test_data/inputs/sine_multitone_1s_1ch_48000_float.wav");
    strcpy(ref_file_path,   "/vendor/qhl/qhdsp/interpolation/test_data/refs/sine_multitone_1s_1ch_96000_float_IIR_interp_REF.wav");
#else
    strcpy(input_file_path, "../../tests/qhdsp/interpolation/test_data/inputs/sine_multitone_1s_1ch_48000_float.wav");
    strcpy(ref_file_path,   "../../tests/qhdsp/interpolation/test_data/refs/sine_multitone_1s_1ch_96000_float_IIR_interp_REF.wav");
#endif

    fp_in = fopen(input_file_path, "rb");
    if (!fp_in) { printf("\nInput file doesn't exist!\n"); return -1; }

    fp_dut = fopen(ref_file_path, "wb");
    if (!fp_dut) { printf("\nCannot open output DUT file!\n"); return -1; }

    fread(&in_hdr, sizeof(in_hdr), 1, fp_in);

    num_input_samples = wav_header_get_num_samples(&in_hdr);
    dut_fmt = in_hdr.audio_format;

    wav_header_create(&dut_hdr,
                      in_hdr.num_channels,
                      in_hdr.sample_rate * INTERPOLATION_FACTOR,
                      in_hdr.bits_per_sample,
                      num_input_samples * INTERPOLATION_FACTOR,
                      dut_fmt);
    fwrite(&dut_hdr, sizeof(dut_hdr), 1, fp_dut);

    if (in_hdr.audio_format == AUDIO_FMT_IEEE_Float_pt) {
        double total_cycles = 0.0, total_us = 0.0;
        unsigned int num_blocks = num_input_samples / BLOCK_SIZE;

        memset(biquad_filter_states_f, 0, (NUM_BIQUADS*2)*sizeof(float));
        for (unsigned int i = 0; i < num_blocks; ++i) {
            fread(&input_buff_f, in_hdr.bits_per_sample/8, BLOCK_SIZE, fp_in);
            measurement_start();
            qhl_iirinterp_af(input_buff_f, filter_coeffs_ptr_f, *biquad_filter_states_f,
                              NUM_BIQUADS, BLOCK_SIZE, INTERPOLATION_FACTOR, output_buff_f);
            measurement_finish();
            total_cycles += (double)measurement_get_cycles();
            total_us     += (double)measurement_get_us();
            fwrite(&output_buff_f, dut_hdr.bits_per_sample/8, BLOCK_SIZE*INTERPOLATION_FACTOR, fp_dut);
        }
        cpc  = total_cycles / (double)num_blocks;
        uspc = total_us     / (double)num_blocks;
        cpm  = cpc  / (double)BLOCK_SIZE;
        uspm = uspc / (double)BLOCK_SIZE;

        printf("Benchmark: bench_iirinterp_af\n");
        printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
        printf("  CPM  (cycles/element) : %10.4f\n", cpm);
        printf("  USPC (us/call)        : %10.6f\n", uspc);
        printf("  USPM (us/element)     : %10.6f\n", uspm);
    } else {
        fclose(fp_in);
        fclose(fp_dut);
        performance_normal();
        return -1;
    }

    fclose(fp_in);
    fclose(fp_dut);
    performance_normal();
    return 0;
}
