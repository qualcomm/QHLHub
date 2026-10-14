// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//
// GTest-integrated accuracy test for qhdsp_crc32_poly
/**=============================================================================
@file
    test_crc32_poly.cpp

@brief
    Accuracy test for qhdsp_crc32_poly (scalar) function

Copyright (c) 2021 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/
#include <iostream>
#include <gtest/gtest.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#if (RUN_ON_HVX != 1)
#include "qhdsp.h"

#define POLY32      0x1EDC6F41
#define BUFFER_SIZE 256
#define NUM_ITERS   100

static void fill_random_input(uint8_t *input, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++)
        input[i] = (uint8_t)(rand() % 256);
}

static void generate_crc32_table(uint32_t GenPoly, uint32_t *crctab)
{
    for (int i = 0; i < 256; i++) {
        uint32_t crc = (uint32_t)i << 24;
        for (int j = 0; j < 8; j++)
            crc = (crc << 1) ^ (crc & 0x80000000 ? GenPoly : 0);
        crctab[i] = crc;
    }
}

static uint32_t generate_ref_output(uint8_t *data, uint32_t length, uint32_t *table)
{
    uint32_t crc_val = 0;
    while (length--)
        crc_val = (crc_val << 8) ^ table[(crc_val >> 24) ^ *data++];
    return crc_val;
}

TEST(CRC32Poly, InvalidInputs)
{
    GTEST_SKIP() << "qhdsp_crc32_poly has no null-guard; no invalid input check applicable.";
}

TEST(CRC32Poly, ValidInputs)
{
    uint32_t crc32_table[256];
    generate_crc32_table(POLY32, crc32_table);

    /* fixed string from original test */
    uint8_t str[] __attribute__((aligned(8))) = "Hello World";
    uint32_t ref_val = generate_ref_output(str, (uint32_t)strlen((const char *)str), crc32_table);
    uint32_t dut_val = qhdsp_crc32_poly(str, (uint32_t)strlen((const char *)str));
    EXPECT_EQ(dut_val, ref_val) << "CRC mismatch on fixed string \"Hello World\"";

    /* random buffers */
    static uint8_t __attribute__((aligned(8))) buf[BUFFER_SIZE];
    for (int iter = 0; iter < NUM_ITERS; iter++) {
        uint32_t len = (uint32_t)(rand() % BUFFER_SIZE) + 1;
        fill_random_input(buf, len);
        uint32_t ref = generate_ref_output(buf, len, crc32_table);
        uint32_t dut = qhdsp_crc32_poly(buf, len);
        EXPECT_EQ(dut, ref) << "CRC mismatch at iteration " << iter << " (len=" << len << ")";
    }
}
int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() {
    std::cout<<"No vector kernel supported for qhl_crc32_poly\n";
    return 0; }
#endif // RUN_ON_HVX == 1
