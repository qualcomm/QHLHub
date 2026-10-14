/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_auw_convert_aqf16.c

@brief
    Convert qfloat16 values to unsigned 32-bit integers using HVX instructions
    Function: qf16 -> uint32

    Function takes an input array of qfloat16 values  and convert them to
    an output array of uint32 values.

=============================================================================**/


#if __HVX_ARCH__ >= 68

#include "qhmath_hvx.h"
#include "hvx_internal.h"
#include "qhmath_hvx_convert.h"
#include <hexagon_types.h>
#include <stddef.h>




/**
 * @brief       Convert input data array from proprietary Qualcomm 16-bit float (qf16) to uint32_t.
 * @param[in]   input   VLEN byte-aligned Input array of elements in qf16 format.
 * @param[out]  output  VLEN byte-aligned Output array of elements in uint32_t format.
 * @param[in]   length  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */

int32_t  qhmath_hvx_auw_convert_aqf16 (qf16_t * x,
                                   uint32_t * qy,
                                   uint32_t n) {
    int i;
    HVX_Vector vxl, vxl_w, vxh_w;
    HVX_VectorPair  vxw_vp;

    int left_over = (n & 63);
    int size_cnt = sizeof(uint32_t);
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
    for( i = 0; i < vect_cnt; i += 64) {
        vxl = *(HVX_Vector *) x ;
        x += 64;
        // Convert qf16 to 32-bit integer
        vxw_vp = qhmath_hvx_vuw_convert_vqf16(vxl);
        vxl_w = Q6_V_lo_W(vxw_vp);
        vxh_w = Q6_V_hi_W(vxw_vp);

        Q6_V_vmem_R(qy) = vxl_w;
        qy += 32;
        Q6_V_vmem_R(qy) = vxh_w;
        qy += 32;

    }
    if(left_over > 0) {

        vxl = *(HVX_Vector *) x ;
        x += 64;
        // Convert qf16 to 32-bit integer
        vxw_vp = qhmath_hvx_vuw_convert_vqf16(vxl);

        vxl_w = Q6_V_lo_W(vxw_vp);

        if(left_over > 32) {
            Q6_V_vmem_R(qy) = vxl_w;
            qy += 32;
            left_over -= 32;
            vxl_w = Q6_V_hi_W(vxw_vp);
        }
        vstu_variable( (void *) qy, left_over * size_cnt, vxl_w);
        qy += left_over;

    }
    /* Return 0 on Success! */
    return 0;
}
#endif //  __HVX_ARCH__ >= 68
