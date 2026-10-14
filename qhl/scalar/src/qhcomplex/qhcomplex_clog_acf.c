/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhcomplex_clog_acf.c

@brief
    Computes the complex natural (base-e) logarithm over the elements of a
    float complex array.

Reference C code
    int32_t qhcomplex_clog_acf(float complex *restrict input, float complex *restrict output, uint32_t size)
    {
        if ((input == NULL) || (output == NULL) || (size == 0)) return -1;
        for (uint32_t i = 0; i < size; i++) output[i] = qhcomplex_clog_f(input[i]);
        return 0;
    }

=============================================================================**/

#include <stdint.h>
#include <stddef.h>
#include "qhcomplex.h"

int32_t qhcomplex_clog_acf(float complex *restrict input, float complex *restrict output, uint32_t size)
{
    if ((input == NULL) || (output == NULL) || (size == 0))
    {
        return -1;
    }

    for (uint32_t i = 0; i < size; i++)
    {
        output[i] = qhcomplex_clog_f(input[i]);
    }

    return 0;
}
