/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
   qhdsp_crc32_poly.c

@brief
    C implementation of the error-detecting function using the CRC-32C algorithm
    Algorithm : CRC-32C
    Polynomial : x^32 + x^28 + x^27 + x^26 + x^25 + x^23 + x^22 + x^20 + x^19 + x^18 + x^14 + x^13 + x^11 + x^10 + x^9 + x^8 + x^6 + 1
    Representation : 0x1EDC6F41

    Input data is in big endian format

=============================================================================**/

#include <stdint.h>
#include <string.h>
#include "qhdsp.h"
#include <hexagon_protos.h>

#define POLY32 0x1EDC6F41     // Hexadecimal representation of the CRC-32C polynomial
#define INV_POLY32 0x1F91CAF6 // Inverse field polynomial of POLY32

inline static uint32_t galois_field_mpy(uint32_t inp1, uint32_t inp2, uint32_t poly, uint32_t inv_poly)
{
    uint64_t long_inp1, long_inp2;

    long_inp1 = Q6_P_pmpyw_RR(inp1, inp2);
    long_inp2 = long_inp1;

    long_inp1 = Q6_P_pmpywxacc_RR(long_inp1, inv_poly, (uint32_t) (long_inp1>>32));
    long_inp2 = Q6_P_pmpywxacc_RR(long_inp2, poly, (uint32_t) (long_inp1>>32));

    return (uint32_t) (long_inp2 & 0xffffffff);
}




uint32_t qhdsp_crc32_poly(uint8_t *in_data, uint32_t length)
{

    uint32_t data_little_endian;
    uint32_t *ptr32_data;
    uint16_t *ptr16_data;
    uint32_t start, end, num_words, mask;
    uint64_t long_crc_out, prod;
    uint32_t crc_out = 0; //Output check value
    uint32_t coeff_i = 0; //Horner coefficient

    start = -((int32_t) in_data);
    mask = 0x7fffffff >> Q6_R_cl0_R(length);
    start = start & mask & 3;
    num_words = length - start;
    end = num_words & 3;
    num_words = num_words >> 2;

    if(start & 1) {
       crc_out = Q6_R_swiz_R(*in_data);
       in_data += 1;

       coeff_i = 0x100;
    }

    if(start & 2) {
       ptr16_data = (uint16_t *) in_data;
       in_data += 2;

       data_little_endian = Q6_R_swiz_R(*ptr16_data);
       prod = galois_field_mpy(crc_out, coeff_i, POLY32, INV_POLY32);

       crc_out = data_little_endian ^ prod;
       coeff_i = 0x10000;
    }

    long_crc_out = (uint64_t) crc_out;

    // iterations = number of 32-bit words
    if(num_words) {

        for(int i=0; i < num_words; i++) {

            ptr32_data = (uint32_t *) in_data;
            in_data+= 4;

            data_little_endian = Q6_R_swiz_R(*ptr32_data);
            prod = Q6_P_pmpyw_RR((uint32_t) long_crc_out, coeff_i);
            long_crc_out = prod ^ ((uint64_t) data_little_endian);
            prod = Q6_P_pmpywxacc_RR(prod, INV_POLY32, prod>>32);

            long_crc_out = Q6_P_pmpywxacc_RR(long_crc_out, prod>>32, POLY32) ;
            coeff_i = POLY32;
        }
    }

    crc_out = (uint32_t) (long_crc_out & 0xffffffff);

    if(end & 2) {
       ptr16_data = (uint16_t *) in_data;
       in_data += 2;

       data_little_endian = Q6_R_swiz_R(*ptr16_data);
       prod = galois_field_mpy(crc_out, coeff_i, POLY32, INV_POLY32);

       crc_out = data_little_endian ^ prod;
       coeff_i = 0x10000;
    }

    if(end & 1) {
       data_little_endian = Q6_R_swiz_R(*in_data);
       prod = galois_field_mpy(crc_out, coeff_i, POLY32, INV_POLY32);

       crc_out = data_little_endian ^ prod;
       coeff_i = 0x100;
    }

    crc_out = galois_field_mpy(crc_out, coeff_i, POLY32, INV_POLY32);

    return crc_out;
}
