/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_aub_convert_aqf16.c

@brief
    Convert qfloat16 values to unsigned 8-bit integers using HVX instructions
    Function: qf16 -> uint8

    Function takes an input array of qfloat16 values  and convert them to
    an output array of uint8 values.

=============================================================================**/


#if __HVX_ARCH__ >= 68

#include "qhmath_hvx.h"
#include "hvx_internal.h"
#include "qhmath_hvx_convert.h"
#include <hexagon_types.h>
#include <stddef.h>


/**
 * @brief       Convert input data array from proprietary Qualcomm 16-bit float (qf16) to uint8_t.
 * @param[in]   input   VLEN byte-aligned Input array of elements in qf16 format.
 * @param[out]  output  VLEN byte-aligned Output array of elements in uint8_t format.
 * @param[in]   length  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */

int32_t  qhmath_hvx_aub_convert_aqf16 (qf16_t * x,
                                  uint8_t * qy,
                                  uint32_t n) {
    int i;
    HVX_Vector vxl, vxh, reql, reqh, req_b;
    int left_over = (n & (VLEN-1));
    int size_cnt = sizeof(int8_t);
    int vect_cnt = n - left_over;
    /* Check input arguments. Return error if any arguments are invalid */
    if ((x == 0) || (qy == 0) || (n == 0)) {
        return -1;
    }
    /* Assume input and output pointers are vector-aligned */
    if ( (( ((uintptr_t) x) & (VLEN-1)) != 0) || (( ((uintptr_t) qy) & (VLEN-1)) != 0) ) {
        return -1;
    }
    /* Handle the size perfectly fitting into a vector */
    for( i = 0; i < vect_cnt; i += VLEN) {
        vxl = *(HVX_Vector *) x ;
        x += 64;
        // Convert qf16 to 16-bit integer
        reql = qhmath_hvx_vuh_convert_vqf16(vxl);

        vxh = *(HVX_Vector *) x ;
        x += 64;
        // Convert qf16 to 16-bit integer
        reqh = qhmath_hvx_vuh_convert_vqf16(vxh);

        req_b = Q6_Vub_vpack_VhVh_sat(reqh, reql);


        Q6_V_vmem_R(qy) = req_b;
        qy += VLEN;
    }
    if(left_over > 0) {

        vxl = *(HVX_Vector *) x ;
        x += 64;
        // Convert qf16 to 16-bit integer
        reql = qhmath_hvx_vuh_convert_vqf16(vxl);

        if (left_over > 64) {
            vxh = *(HVX_Vector *) x ;
            x += 64;
            // Convert qf16 to 16-bit integer
            reqh = qhmath_hvx_vuh_convert_vqf16(vxh);
        }
        req_b = Q6_Vub_vpack_VhVh_sat(reqh, reql);

        vstu_variable( (void *) qy, left_over * size_cnt, req_b);
        qy += left_over;

    }
    /* Return 0 on Success! */
    return 0;
}
#endif // __HVX_ARCH__ >= 68
