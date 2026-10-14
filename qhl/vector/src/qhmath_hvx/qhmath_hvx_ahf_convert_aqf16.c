/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
  qhmath_hvx_vqhf_convert_vqf16.c

@brief
    Convert  qf16 to IEEE 16-bit float format using HVX instructions
    Function: qf16 -> half float

    Function takes an input array of qf16 format and convert them to
    IEEE half float format and store in an output array of __fp16.

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include "qhmath_hvx.h"
#include "hvx_internal.h"
#include "qhmath_hvx_convert.h"
#include <hexagon_types.h>
#include <stddef.h>

/**
 * @brief       Convert input data array from Qualcomm 16-bit float (qf16) to IEEE half float format
 * @param[in]   input   VLEN byte-aligned Input array of elements in qf16 format.
 * @param[out]  output  VLEN byte-aligned Output array of elements in IEEE half float format.
 * @param[in]   length  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */

int32_t qhmath_hvx_ahf_convert_aqf16 (qf16_t * x,
                                 __fp16 * qy,                  //quantized output
                                 uint32_t npoints) {
    int i;
    HVX_Vector vxl, vout;

    int left_over = (npoints & 63);
    int vect_cnt = npoints - left_over;
    int size_cnt = sizeof(__fp16);
    /* Check input arguments. Return error if any arguments are invalid */
    if ((x == 0) || (qy == 0) || (npoints == 0)) {
        return -1;
    }
    /* Assume input and output pointers are vector-aligned */
    if ( (( ((uintptr_t) x) & (VLEN-1)) != 0) || (( ((uintptr_t) qy) & (VLEN-1)) != 0) ) {
        return -1;
    }
    /* Handle the size perfectly fitting into a vector */
    for(i = 0; i < vect_cnt; i += 64) {

        vxl = *(HVX_Vector *) x;
        x += 64;
        // Convert qf16 to 16-bit float
        vout = qhmath_hvx_vhf_convert_vqf16(vxl);
        Q6_V_vmem_R(qy) = vout;
        qy += 64;
     }
     if (left_over > 0) {

        vxl = *(HVX_Vector *) x;
        x += 64;
        // Convert qf16 to 16-bit float
        vout = qhmath_hvx_vhf_convert_vqf16(vxl);

        vstu_variable( (void *) qy, left_over * size_cnt, vout);

        qy += left_over;
     }
    /* Return 0 on Success! */
     return 0;
}

#endif //  __HVX_ARCH__ >= 68
