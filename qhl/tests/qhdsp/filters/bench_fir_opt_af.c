// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//
// Split from test_bench_fir_opt_af.c — benchmark-only, macro-free
#include <stdio.h>
#include <string.h>
#if __hexagon__
    #include <qhmath.h>
    #include <qhcomplex.h>
    #include <hexagon_cache.h>
#endif

#if (RUN_ON_HVX != 1)
    #include "qhdsp.h"
    #include "qhdsp_fir.h"
#endif
#include "qhl_common.h"
#include "../common/wav_file_handle.h"
#include "test_data/coeffs/fir_coeffs_f.h"

//#define NR_OF_ITERATIONS 10000
#define BLOCK_SIZE 64
#define NUM_FILT_TAPS 64

char input_file_path[512];
char dut_file_path_ASM[512];

float input_buff_f_ASM[BLOCK_SIZE+NUM_FILT_TAPS-1];
float_a8_t output_buff_f_ASM[BLOCK_SIZE];
float *filter_coeffs_ptr_f;

static int32_t qhl_fir_af_asm_opt(const float *in_samples, const float *coefs,
                                   float_a8_t *out_samples, uint32_t taps, uint32_t length)
{
    #if (RUN_ON_HVX == 1)
        return 0;
    #else
        return qhdsp_fir_af_asm_opt(in_samples, coefs, out_samples, taps, length);
    #endif
}

int main(int argc, char *argv[])
{
    #if (RUN_ON_HVX == 1)
        printf("Not supported for vector\n");
        return 0;
    #endif

    FILE *fp_in, *fp_dut_ASM;
    wav_header input_file_wav_header, dut_file_wav_header;
    uint32_t num_input_samples;
    uint16_t dut_file_audio_format;
    double cpc, cpm, uspc, uspm;

    performance_high();

    filter_coeffs_ptr_f = fir_coeffs_2kHz_LP_64taps_f;
    if(NUM_FILT_TAPS > 64) {
        float *filter_coeffs_buff_f = (float*)memalign(8, NUM_FILT_TAPS*sizeof(float));
        int tap_iters = NUM_FILT_TAPS/64;
        int tap_leftovers = NUM_FILT_TAPS%64;
        for(int i=0;i<tap_iters;i++) {
            memcpy(filter_coeffs_buff_f + i*64, filter_coeffs_ptr_f, 64*sizeof(float));
        }
        memcpy(filter_coeffs_buff_f + tap_iters*64, filter_coeffs_ptr_f, tap_leftovers*sizeof(float));
        filter_coeffs_ptr_f = filter_coeffs_buff_f;
    }

#ifndef SIM_RUN
    strcpy(input_file_path, "/vendor/qhl/qhdsp/filters/test_data/inputs/White_noise_m6dBFs_2s_1ch_48000_float.wav");
    strcpy(dut_file_path_ASM, "/vendor/qhl/qhdsp/filters/test_data/outputs/White_noise_m6dBFs_2s_1ch_48000_float_FIR_LPF_2kHz_DUT_ASM.wav");
#else
    strcpy(input_file_path, "../../tests/qhdsp/filters/test_data/inputs/White_noise_m6dBFs_2s_1ch_48000_float.wav");
    strcpy(dut_file_path_ASM, "../../tests/qhdsp/filters/test_data/outputs/White_noise_m6dBFs_2s_1ch_48000_float_FIR_LPF_2kHz_DUT_ASM.wav");
#endif

    fp_in = fopen(input_file_path, "rb"); if(!fp_in){ printf("\nInput file doesn't exist!\n"); return -1; }
    fp_dut_ASM = fopen(dut_file_path_ASM, "wb"); if(!fp_dut_ASM){ printf("\nCannot open output DUT ASM file!\n"); return -1; }

    fread(&input_file_wav_header, sizeof(input_file_wav_header), 1, fp_in);

    num_input_samples = wav_header_get_num_samples(&input_file_wav_header);
    dut_file_audio_format = input_file_wav_header.audio_format;
    wav_header_create(&dut_file_wav_header, input_file_wav_header.num_channels, input_file_wav_header.sample_rate, input_file_wav_header.bits_per_sample, num_input_samples, dut_file_audio_format);
    fwrite(&dut_file_wav_header, sizeof(dut_file_wav_header), 1, fp_dut_ASM);

    if (input_file_wav_header.audio_format == AUDIO_FMT_IEEE_Float_pt) {
        double total_cycles = 0.0, total_us = 0.0;
        uint32_t num_blocks = num_input_samples / BLOCK_SIZE;

        memset(input_buff_f_ASM, 0, (BLOCK_SIZE+NUM_FILT_TAPS-1)*sizeof(float));

        for(uint32_t i = 0; i < num_blocks; i++) {
            float input_tmp[BLOCK_SIZE];
            fread(&input_tmp, input_file_wav_header.bits_per_sample/8, BLOCK_SIZE, fp_in);
            memcpy((void*)&input_buff_f_ASM[NUM_FILT_TAPS-1], (const void*)&input_tmp, BLOCK_SIZE*sizeof(float));

            hexagon_buffer_cleaninv((uint8_t*)input_buff_f_ASM, (BLOCK_SIZE+NUM_FILT_TAPS-1)*sizeof(float));
            hexagon_buffer_cleaninv((uint8_t*)filter_coeffs_ptr_f, NUM_FILT_TAPS*sizeof(float));
            measurement_start();
            qhl_fir_af_asm_opt(input_buff_f_ASM, filter_coeffs_ptr_f, output_buff_f_ASM, NUM_FILT_TAPS, BLOCK_SIZE);
            measurement_finish();
            total_cycles += (double)(measurement_get_cycles());
            total_us     += (double)(measurement_get_us());

            fwrite(&output_buff_f_ASM, dut_file_wav_header.bits_per_sample/8, BLOCK_SIZE, fp_dut_ASM);
        }
        cpc  = total_cycles / (double)num_blocks;
        uspc = total_us     / (double)num_blocks;
        cpm  = cpc  / (double)BLOCK_SIZE;
        uspm = uspc / (double)BLOCK_SIZE;

        printf("Benchmark: bench_fir_opt_af\n");
        printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
        printf("  CPM  (cycles/element) : %10.4f\n", cpm);
        printf("  USPC (us/call)        : %10.6f\n", uspc);
        printf("  USPM (us/element)     : %10.6f\n", uspm);
    } else {
        fclose(fp_in); fclose(fp_dut_ASM);
        performance_normal();
        return -1;
    }

    fclose(fp_in); fclose(fp_dut_ASM);
    performance_normal();
    return 0;
}
