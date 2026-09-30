/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
#if RUN_ON_HVX == 1
/**=============================================================================
@file
    bench_fir_af.c

@brief
    Benchmark for measuring performance of qhdsp_hvx_bkfir_af function.
    Macro-free version — reports CPC/CPM/USPC/USPM.

Copyright (c) 2020 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#if __HEXAGON_ARCH__ >= 68

#include <stdio.h>
#include <stdlib.h>
#include <hexagon_cache.h>
#include "qhl_common.h"
#include "qhdsp_hvx.h"
#include <math.h>

//#define NR_OF_ITERATIONS 10000
#define VLEN 128

void init_data(float *input, uint32_t length, float lo, float hi)
{
    for (uint32_t i = 0; i < length; ++i)
    {
        input[i] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
    }
}

int main(int argc, char* argv[])
{
    int32_t blockSize, numTaps;
    double cpc, cpm, uspc, uspm;

    if (argc != 3)
    {
        printf("Error: Usage is %s <blockSize> <numTaps>\n", argv[0]);
        return 1;
    }

    blockSize  = atoi(argv[1]);
    numTaps    = atoi(argv[2]);

    float *input  = memalign(VLEN, (blockSize+numTaps)*sizeof(float));
    float *coefs  = memalign(VLEN, numTaps*sizeof(float));
    float *output = memalign(VLEN, blockSize*sizeof(float));

    if (input == NULL || coefs == NULL || output == NULL)
    {
        printf("Error: Could not allocate Memory for image\n");
        return 1;
    }

    init_data((float *)coefs, numTaps, -1.0f, 1.0f);
    init_data((float *)input, blockSize+numTaps, -1.0f, 1.0f);

    double total_cycles = 0.0, total_us = 0.0;
    for (int32_t i = 0; i < NR_OF_ITERATIONS; ++i)
    {
        hexagon_buffer_cleaninv((const uint8_t *)input, (blockSize+numTaps)*sizeof(float));
        measurement_start();
        qhdsp_hvx_bkfir_af(input, coefs, numTaps, blockSize, output);
        measurement_finish();
        total_cycles += measurement_get_cycles();
        total_us     += measurement_get_us();
    }

    cpc  = total_cycles / (double)NR_OF_ITERATIONS;
    uspc = total_us     / (double)NR_OF_ITERATIONS;
    cpm  = cpc  / (double)blockSize;
    uspm = uspc / (double)blockSize;

    printf("Benchmark: bench_fir_af\n");
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    free(input);
    free(coefs);
    free(output);

    return 0;
}

#else /* __HEXAGON_ARCH__ >= 68 */
#include <stdio.h>
int main()
{
    printf("HVX float is not supported for this architecture.\n");
    return 0;
}
#endif /* __HEXAGON_ARCH__ >= 68 */
#else
// Split from test_bench_fir_af.c — benchmark-only, macro-free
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

float input_buff_f_ASM[BLOCK_SIZE];
float delay_line_ASM[BLOCK_SIZE + NUM_FILT_TAPS - 1];
float_a8_t output_buff_f_ASM[BLOCK_SIZE];
float *filter_coeffs_ptr_f;

int main(int argc, char *argv[])
{
    FILE *fp_in, *fp_dut_ASM;
    wav_header input_file_wav_header, dut_file_wav_header;
    uint32_t num_input_samples;
    uint16_t dut_file_audio_format;
    double cpc, cpm, uspc, uspm;

    performance_high();

    filter_coeffs_ptr_f = fir_coeffs_2kHz_LP_64taps_f;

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

        memset(delay_line_ASM, 0, (BLOCK_SIZE + NUM_FILT_TAPS - 1)*sizeof(float));

        for(uint32_t i = 0; i < num_blocks; i++) {
            fread(&input_buff_f_ASM, input_file_wav_header.bits_per_sample/8, BLOCK_SIZE, fp_in);

            hexagon_buffer_cleaninv((uint8_t*)input_buff_f_ASM, BLOCK_SIZE*sizeof(float));
            hexagon_buffer_cleaninv((uint8_t*)filter_coeffs_ptr_f, NUM_FILT_TAPS*sizeof(float));
            measurement_start();
            qhdsp_fir_af(input_buff_f_ASM, delay_line_ASM, filter_coeffs_ptr_f, NUM_FILT_TAPS, BLOCK_SIZE, output_buff_f_ASM);
            measurement_finish();
            total_cycles += (double)(measurement_get_cycles());
            total_us     += (double)(measurement_get_us());

            fwrite(&output_buff_f_ASM, dut_file_wav_header.bits_per_sample/8, BLOCK_SIZE, fp_dut_ASM);
        }
        cpc  = total_cycles / (double)num_blocks;
        uspc = total_us     / (double)num_blocks;
        cpm  = cpc  / (double)BLOCK_SIZE;
        uspm = uspc / (double)BLOCK_SIZE;

        printf("Benchmark: bench_fir_af\n");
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
#endif // RUN_ON_HVX == 1
