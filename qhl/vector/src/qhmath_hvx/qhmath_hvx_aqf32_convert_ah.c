/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_aqf32_convert_ah.c

@brief
    Convert 16-bit integers to  qfloat32 format using HVX instructions
    Function: int16 -> qf32

    Function takes an input array of int16 values and convert them to
    qfloat32 and store in an output array of qfloat32.

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include "qhmath_hvx.h"
#include "hvx_internal.h"
#include "qhmath_hvx_convert.h"
#include <hexagon_types.h>
#include <stddef.h>


/**
 * @brief       Convert input data array from int16_t format to Qualcomm 32-bit float (qf32).
 * @param[in]   input   VLEN byte-aligned Input array of elements in int16_t format.
 * @param[out]  output  VLEN byte-aligned Output array of elements in qf32 format.
 * @param[in]   length  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */

int32_t qhmath_hvx_aqf32_convert_ah (int16_t * x,
                                 qf32_t * qy,                  //quantized output
                                 uint32_t npoints) {
    int i;
    HVX_VectorPair  vxh_vxl;
    HVX_Vector vx, vxh, vxl, vout;

    int left_over = (npoints & 63);
    int vec_cnt = npoints - left_over;
    int size_fac = sizeof(qf32_t);

    /* Check input arguments. Return error if any arguments are invalid */
    if ((x == 0) || (qy == 0) || (npoints == 0)) {
        return -1;
    }
    /* Assume input and output pointers are vector-aligned */
    if ( (( ((uintptr_t) x) & (VLEN-1)) != 0) || (( ((uintptr_t) qy) & (VLEN-1)) != 0) ) {
        return -1;
    }
    /* Handle the size perfectly fitting into a vector */
    for(i = 0; i < vec_cnt; i += 64) {

        vx = *(HVX_Vector *) x;
        x += 64;
        // Sign-extend half words to Words
        vxh_vxl = Q6_Ww_vunpack_Vh(vx);
        vxl = Q6_V_lo_W(vxh_vxl);

        vxh = Q6_V_hi_W(vxh_vxl);

        // Convert 32-bit integer to qf32
        Q6_V_vmem_R(qy) = qhmath_hvx_vqf32_convert_vw(vxl);
        qy += 32;
        // Convert 32-bit integer to qf32
        Q6_V_vmem_R(qy) = qhmath_hvx_vqf32_convert_vw(vxh);
        qy += 32;
    }
    /*Handle the Remaining size that doesnt fill entirely an HVX vector */
    if (left_over > 32 ) {
        vx = *(HVX_Vector *) x;
        x += 64;

        vxh_vxl = Q6_Ww_vunpack_Vh(vx);
        vxl = Q6_V_lo_W(vxh_vxl);
        vxh = Q6_V_hi_W(vxh_vxl);

        // Convert 32-bit integer to qf32
        Q6_V_vmem_R(qy) = qhmath_hvx_vqf32_convert_vw(vxl);
        qy += 32;
        // Convert 32-bit integer to qf32
        vout = qhmath_hvx_vqf32_convert_vw(vxh);

        vstu_variable( (void *) qy, left_over * size_fac, vout);
        qy += left_over;

    } else if ( (left_over > 0) && (left_over <=32) ) {
        vx = *(HVX_Vector *) x;
        x += 64;

        vxh_vxl = Q6_Ww_vunpack_Vh(vx);
        vxl = Q6_V_lo_W(vxh_vxl);
        // Convert 32-bit integer to qf32
        vout = qhmath_hvx_vqf32_convert_vw(vxl);

        vstu_variable( (void *) qy, left_over * size_fac, vout);
        qy += left_over;
    }
    /* Return zero on Success! */
    return 0;

}
#endif //  __HVX_ARCH__ >= 68
