/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
  qhmath_hvx_aqf16_convert_ahf.c

@brief
    Convert  IEEE 16-bit float to  qfloat16 format using HVX instructions
    Function: half float -> qf16

    Function takes an input array of IEEE half float values and convert them to
    qfloat16 and store in an output array of qfloat16.

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include "qhmath_hvx.h"
#include "hvx_internal.h"
#include "qhmath_hvx_convert.h"
#include <hexagon_types.h>
#include <stddef.h>

// Return qf16 as a raw vector to bypass v79+ qfloat store restrictions.
static inline HVX_Vector qhmath_hvx_vqf16_as_raw(HVX_Vector v)
{
    __asm__("" : "+v"(v));
    return v;
}
/**
 * @brief       Convert input data array from IEEE half float format to Qualcomm 16-bit float (qf16).
 * @param[in]   input   VLEN byte-aligned Input array of elements in IEEE half float  format.
 * @param[out]  output  VLEN byte-aligned Output array of elements in qf16 format.
 * @param[in]   length  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */

int32_t qhmath_hvx_aqf16_convert_ahf (__fp16 * x,
                                  qf16_t * qy,                  //quantized output
                                  uint32_t npoints) {
    int i;
    HVX_Vector vxl, vout;

    int left_over = (npoints & 63);
    int vect_cnt = npoints - left_over;
    int size_cnt = sizeof(qf16_t);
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
        // Store qf16 directly without converting it back to IEEE half format.
        vout = qhmath_hvx_vqf16_convert_vhf(vxl);
        Q6_V_vmem_R(qy) = qhmath_hvx_vqf16_as_raw(vout);
        qy += 64;
     }
     if (left_over > 0) {

        vxl = *(HVX_Vector *) x;
        x += 64;
        // Convert 16-bit float to qf16
        vout = qhmath_hvx_vqf16_convert_vhf(vxl);

        vstu_variable( (void *) qy, left_over * size_cnt, qhmath_hvx_vqf16_as_raw(vout));

        qy += left_over;
     }
    /* Return 0 on Success! */
     return 0;
}

#endif //  __HVX_ARCH__ >= 68
