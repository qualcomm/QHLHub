/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
#if RUN_ON_HVX == 1
/**=============================================================================
@file
    bench_fir_ah.c

@brief
    Benchmark for measuring performance of qhdsp_hvx_bkfir_ah function.
    Macro-free version — reports CPC/CPM/USPC/USPM.

Copyright (c) 2020 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <hexagon_cache.h>
#include "qhdsp_hvx.h"
#include "qhl_common.h"

//#define NR_OF_ITERATIONS 10000

#undef ARR_LEN
#define ARR_LEN 4096

static range_int16_t ranges0[] =
{
    { -1000, -100  },
    { -100,   100  },
    {  100,   1000 }
};

#define MAX_TAPS_SIZE (4096)

static int16_t __attribute__((aligned(128))) input[ARR_LEN + MAX_TAPS_SIZE];
static int16_t __attribute__((aligned(128))) coeffs[ARR_LEN];
static int16_t __attribute__((aligned(128))) output[ARR_LEN];

#define RANGE_CNT0   (sizeof(ranges0)/sizeof(*ranges0))

int main(void)
{
    double cpc, cpm, uspc, uspm;

    printf("Benchmark for qhdsp_hvx_bkfir_ah function:\n");

    INIT_INPUT_INT16(input, ARR_LEN + MAX_TAPS_SIZE, ranges0, RANGE_CNT0, RAND_MAX)
    INIT_INPUT_INT16(coeffs, ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX)

    for (uint32_t i = 256; i <= ARR_LEN; i += i)
    {
        for (uint32_t j = 64; j <= i; j += 64)
        {
            double total_cycles = 0.0, total_us = 0.0;

            for (uint32_t k = 0; k < NR_OF_ITERATIONS; ++k)
            {
                hexagon_buffer_cleaninv((uint8_t *)input, (i + j) * sizeof(int16_t));
                measurement_start();
                qhdsp_hvx_bkfir_ah(input, coeffs, j, i, output);
                measurement_finish();
                total_cycles += measurement_get_cycles();
                total_us     += measurement_get_us();
            }

            cpc  = total_cycles / (double)NR_OF_ITERATIONS;
            uspc = total_us     / (double)NR_OF_ITERATIONS;
            cpm  = cpc  / (double)i;
            uspm = uspc / (double)i;

            printf("Benchmark: bench_fir_ah (input=%u taps=%u)\n", i, j);
            printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
            printf("  CPM  (cycles/element) : %10.4f\n", cpm);
            printf("  USPC (us/call)        : %10.6f\n", uspc);
            printf("  USPM (us/element)     : %10.6f\n", uspm);
        }

        printf("\n");
    }

    return 0;
}
#else
// Split from test_bench_fir_ah.c — benchmark-only, macro-free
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
#include "test_data/coeffs/fir_coeffs_h.h"

#undef NR_OF_ITERATIONS

#undef NR_OF_ITERATIONS

#undef NR_OF_ITERATIONS

#define NR_OF_ITERATIONS 10000
#define BLOCK_SIZE 64
#define NUM_FILT_TAPS 64

char input_file_path[512];
char dut_file_path_ASM[512];

int16_a8_t input_buff_h_ASM[BLOCK_SIZE + NUM_FILT_TAPS - 1];
int16_a8_t output_buff_h_ASM[BLOCK_SIZE];
int16_t *filter_coeffs_ptr_h;
int16_a8_t filter_coeffs_h[NUM_FILT_TAPS];

int main(int argc, char *argv[])
{
    FILE *fp_in, *fp_dut_ASM;
    wav_header input_file_wav_header, dut_file_wav_header;
    uint32_t num_input_samples;
    uint16_t dut_file_audio_format;
    double cpc, cpm, uspc, uspm;

    performance_high();

    filter_coeffs_ptr_h = fir_coeffs_2kHz_LP_64taps_h;
    memcpy((void*)filter_coeffs_h, (const void*)filter_coeffs_ptr_h, NUM_FILT_TAPS*sizeof(int16_t));

#ifndef SIM_RUN
    strcpy(input_file_path, "/vendor/qhl/qhdsp/filters/test_data/inputs/White_noise_m6dBFs_2s_1ch_48000_16bPCM.wav");
    strcpy(dut_file_path_ASM, "/vendor/qhl/qhdsp/filters/test_data/outputs/White_noise_m6dBFs_2s_1ch_48000_16bPCM_FIR_LPF_2kHz_DUT_ASM.wav");
#else
    strcpy(input_file_path, "../../tests/qhdsp/filters/test_data/inputs/White_noise_m6dBFs_2s_1ch_48000_16bPCM.wav");
    strcpy(dut_file_path_ASM, "../../tests/qhdsp/filters/test_data/outputs/White_noise_m6dBFs_2s_1ch_48000_16bPCM_FIR_LPF_2kHz_DUT_ASM.wav");
#endif

    fp_in = fopen(input_file_path, "rb"); if(!fp_in){ printf("\nInput file doesn't exist!\n"); return -1; }
    fp_dut_ASM = fopen(dut_file_path_ASM, "wb"); if(!fp_dut_ASM){ printf("\nCannot open output DUT ASM file!\n"); return -1; }

    fread(&input_file_wav_header, sizeof(input_file_wav_header), 1, fp_in);

    num_input_samples = wav_header_get_num_samples(&input_file_wav_header);
    dut_file_audio_format = input_file_wav_header.audio_format;
    wav_header_create(&dut_file_wav_header, input_file_wav_header.num_channels, input_file_wav_header.sample_rate, input_file_wav_header.bits_per_sample, num_input_samples, dut_file_audio_format);
    fwrite(&dut_file_wav_header, sizeof(dut_file_wav_header), 1, fp_dut_ASM);

    if (input_file_wav_header.audio_format == AUDIO_FMT_Uncompressed_PCM) {
        if (input_file_wav_header.bits_per_sample == 16) {
            double total_cycles = 0.0, total_us = 0.0;
            uint32_t num_blocks = num_input_samples / BLOCK_SIZE;

            memset(input_buff_h_ASM, 0, (BLOCK_SIZE + NUM_FILT_TAPS)*sizeof(int16_t));

            for(uint32_t i = 0; i < num_blocks; i++) {
                fread(&input_buff_h_ASM[NUM_FILT_TAPS-1], input_file_wav_header.bits_per_sample/8, BLOCK_SIZE, fp_in);

                hexagon_buffer_cleaninv((uint8_t*)input_buff_h_ASM, BLOCK_SIZE*sizeof(int16_t));
                hexagon_buffer_cleaninv((uint8_t*)filter_coeffs_h, NUM_FILT_TAPS*sizeof(int16_t));
                measurement_start();
                qhdsp_fir_ah(input_buff_h_ASM, filter_coeffs_h, NUM_FILT_TAPS, BLOCK_SIZE, output_buff_h_ASM);
                measurement_finish();
                total_cycles += (double)(measurement_get_cycles());
                total_us     += (double)(measurement_get_us());

                fwrite(&output_buff_h_ASM, dut_file_wav_header.bits_per_sample/8, BLOCK_SIZE, fp_dut_ASM);
            }
            cpc  = total_cycles / (double)num_blocks;
            uspc = total_us     / (double)num_blocks;
            cpm  = cpc  / (double)BLOCK_SIZE;
            uspm = uspc / (double)BLOCK_SIZE;

            printf("Benchmark: bench_fir_ah\n");
            printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
            printf("  CPM  (cycles/element) : %10.4f\n", cpm);
            printf("  USPC (us/call)        : %10.6f\n", uspc);
            printf("  USPM (us/element)     : %10.6f\n", uspm);
        } else {
            fclose(fp_in); fclose(fp_dut_ASM);
            performance_normal();
            return -1;
        }
    } else {
        fclose(fp_in); fclose(fp_dut_ASM);
        performance_normal();
        return -1;
    }

    fclose(fp_in); fclose(fp_dut_ASM);
    performance_normal();
    return 0;
}
#endif // RUN_ON_HVX == 1
