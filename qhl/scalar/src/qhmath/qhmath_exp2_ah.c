/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_exp2_ah.c

@brief
    Computes base-2 exponential over the elements of 16-bit input array.

=============================================================================**/

#include <stdio.h>
#include <stdint.h>
#include "qhmath.h"
#include "qhmath_macros.h"

int32_t qhmath_exp2_ah(int16_t *input, uint32_t *output, uint32_t size)
{
    QHMATH_VECTORIZE_FUN (qhmath_exp2_h, output, size, input)
}
