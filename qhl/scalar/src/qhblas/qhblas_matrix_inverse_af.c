/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_matrix_inverse_af.c

@brief
    Calculates matrix inversion for NxN matrix of float values, where N is 2,3 or 4.

    Function prototype
        int32_t qhblas_matrix_inverse_af(float *input_matrix, float *output_matrix, uint32_t dimension);

=============================================================================**/

#include <stdint.h>
#include <stdlib.h>
#include "qhmath.h"
#include "qhblas.h"
#include "qhblas_internal.h"


#define float_a8_t __attribute__ ((__aligned__(8))) float

int32_t qhblas_matrix_inverse_af(float_a8_t *input_data, float_a8_t* output_data, uint32_t dimension)
{
    if ((input_data == NULL) || (output_data == NULL) || (dimension == 0) || (dimension > 4) )
    {
        return (-1);
    }

    int32_t status = 0;

    switch(dimension)
    {
        case 1:
            if (input_data[0] != 0)
            {
                output_data[0] = 1/input_data[0];
            }
            else
            {
                status = -1;
            }
            break;
        case 2:
            status = __qhblas_matrix_inverse2x2_af(input_data, output_data);
            break;
        case 3:
            status = __qhblas_matrix_inverse3x3_af(input_data, output_data);
            break;
        case 4:
            status = __qhblas_matrix_inverse4x4_af(input_data, output_data);
            break;
        default:
            status = -1;
            break;
    }

    return status;
}
