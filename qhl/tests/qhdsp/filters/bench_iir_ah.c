// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//
// Split from test_bench_iir_ah.c — benchmark-only, macro-free
#include <stdio.h>
#include <string.h>
#if __hexagon__
    #include <qhmath.h>
    #include <qhcomplex.h>
    #include <hexagon_cache.h>
#endif

#if (RUN_ON_HVX != 1)
    #include "qhdsp.h"
    #include "qhdsp_iir.h"
#endif
#include "qhl_common.h"
#include "../common/wav_file_handle.h"
#include "test_data/coeffs/iir_coeffs_h.h"

//#define NR_OF_ITERATIONS 10000
#define BLOCK_SIZE 64
#define NUM_BIQUADS 5

char input_file_path[512];
char dut_file_path_ASM[512];

int16_t input_buff_h_ASM[BLOCK_SIZE];
int16_t output_buff_h_ASM[BLOCK_SIZE];
int16_t *filter_coeffs_ptr_h;
int64_t biquad_filter_states_h_ASM[NUM_BIQUADS][2];

static int32_t qhl_iir_ah(const int16_t *in_samples, const int16_t *coefs, int64_t *states,
                           uint32_t num_biquads, uint32_t length, int16_t *out_samples)
{
    #if (RUN_ON_HVX == 1)
        return 0;
    #else
        return qhdsp_iir_ah(in_samples, coefs, states, num_biquads, length, out_samples);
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
    uint32_t num_input_samples; uint16_t dut_file_audio_format;
    double cpc, cpm, uspc, uspm;

    performance_high();

    filter_coeffs_ptr_h = *iir_coeffs_2kHz_LP_h;

#ifndef SIM_RUN
    strcpy(input_file_path, "/vendor/qhl/qhdsp/filters/test_data/inputs/White_noise_m6dBFs_2s_1ch_48000_16bPCM.wav");
    strcpy(dut_file_path_ASM, "/vendor/qhl/qhdsp/filters/test_data/outputs/White_noise_m6dBFs_2s_1ch_48000_16bPCM_IIR_LPF_2kHz_DUT_ASM.wav");
#else
    strcpy(input_file_path, "../../tests/qhdsp/filters/test_data/inputs/White_noise_m6dBFs_2s_1ch_48000_16bPCM.wav");
    strcpy(dut_file_path_ASM, "../../tests/qhdsp/filters/test_data/outputs/White_noise_m6dBFs_2s_1ch_48000_16bPCM_IIR_LPF_2kHz_DUT_ASM.wav");
#endif

    fp_in=fopen(input_file_path,"rb"); if(!fp_in){ printf("\nInput file doesn't exist!\n"); return -1; }
    fp_dut_ASM=fopen(dut_file_path_ASM,"wb"); if(!fp_dut_ASM){ printf("\nCannot open output DUT ASM file!\n"); return -1; }

    fread(&input_file_wav_header,sizeof(input_file_wav_header),1,fp_in);

    num_input_samples = wav_header_get_num_samples(&input_file_wav_header);
    dut_file_audio_format = input_file_wav_header.audio_format;
    wav_header_create(&dut_file_wav_header, input_file_wav_header.num_channels, input_file_wav_header.sample_rate, input_file_wav_header.bits_per_sample, num_input_samples, dut_file_audio_format);
    fwrite(&dut_file_wav_header,sizeof(dut_file_wav_header),1,fp_dut_ASM);

    if(input_file_wav_header.audio_format==AUDIO_FMT_Uncompressed_PCM){
        if(input_file_wav_header.bits_per_sample==16){
            double total_cycles = 0.0, total_us = 0.0;
            uint32_t num_blocks = num_input_samples / BLOCK_SIZE;

            memset(biquad_filter_states_h_ASM,0,(NUM_BIQUADS*2)*sizeof(int64_t));
            for(uint32_t i=0;i<num_blocks;i++){
                fread(&input_buff_h_ASM, input_file_wav_header.bits_per_sample/8, BLOCK_SIZE, fp_in);

                hexagon_buffer_cleaninv((uint8_t*)input_buff_h_ASM, BLOCK_SIZE*sizeof(int16_t));
                measurement_start();
                qhl_iir_ah(input_buff_h_ASM, filter_coeffs_ptr_h, *biquad_filter_states_h_ASM, NUM_BIQUADS, BLOCK_SIZE, output_buff_h_ASM);
                measurement_finish();
                total_cycles += (double)(measurement_get_cycles());
                total_us     += (double)(measurement_get_us());

                fwrite(&output_buff_h_ASM, dut_file_wav_header.bits_per_sample/8, BLOCK_SIZE, fp_dut_ASM);
            }
            cpc  = total_cycles / (double)num_blocks;
            uspc = total_us     / (double)num_blocks;
            cpm  = cpc  / (double)BLOCK_SIZE;
            uspm = uspc / (double)BLOCK_SIZE;

            printf("Benchmark: bench_iir_ah\n");
            printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
            printf("  CPM  (cycles/element) : %10.4f\n", cpm);
            printf("  USPC (us/call)        : %10.6f\n", uspc);
            printf("  USPM (us/element)     : %10.6f\n", uspm);
        } else {
            performance_normal(); fclose(fp_in); fclose(fp_dut_ASM); return -1;
        }
    } else {
        performance_normal(); fclose(fp_in); fclose(fp_dut_ASM); return -1;
    }

    fclose(fp_in); fclose(fp_dut_ASM);
    performance_normal();
    return 0;
}
