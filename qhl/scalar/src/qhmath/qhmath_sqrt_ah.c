/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_sqrt_ah.c

@brief
    Computes the square root over the elements of 16-bit input array and stores
    results to the output array.

=============================================================================**/

#include <stdio.h>
#include <stdint.h>
#include "qhmath.h"
#include "qhmath_macros.h"

int32_t qhmath_sqrt_ah(uint16_t *input, uint16_t *output, uint32_t size)
{
    QHMATH_VECTORIZE_FUN (qhmath_sqrt_h, output, size, input)
}
