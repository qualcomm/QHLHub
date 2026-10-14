/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
  qhmath_hvx_aqf16_convert_aub.c

@brief
    Convert  unsigned 8-bit integers to  qfloat16 format using HVX instructions
    Function: uint8 -> qf16

    Function takes an input array of uint8 values and convert them to
    qfloat16 and store in an output array of qfloat16.

=============================================================================**/


#if __HVX_ARCH__ >= 68

#include "qhmath_hvx.h"
#include "hvx_internal.h"
#include "qhmath_hvx_convert.h"
#include <hexagon_types.h>
#include <stddef.h>


/**
 * @brief       Convert input data array from uint8_t format to Qualcomm 16-bit float (qf16).
 * @param[in]   input   VLEN byte-aligned Input array of elements in uint8_t format.
 * @param[out]  output  VLEN byte-aligned Output array of elements in qf16 format.
 * @param[in]   length  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */

int32_t qhmath_hvx_aqf16_convert_aub (uint8_t * x,
                                 qf16_t * qy,                  //quantized output
                                 uint32_t npoints) {
    int i;
    HVX_Vector vx, vxl, vxh, vout;
    HVX_VectorPair  vxh_vp;

    int left_over = (npoints & (VLEN-1));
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
    for(i = 0; i < vect_cnt; i += VLEN) {

        vx = *(HVX_Vector *) x;
        x += VLEN;
        vxh_vp = Q6_Wuh_vunpack_Vub(vx);
        vxl = Q6_V_lo_W(vxh_vp);
        vxh = Q6_V_hi_W(vxh_vp);

        // Convert unsigned 16-bit integer to qf16
        Q6_V_vmem_R(qy) = qhmath_hvx_vqf16_convert_vuh(vxl);
        qy += 64;
        // Convert unsigned 16-bit integer to qf16
        Q6_V_vmem_R(qy) = qhmath_hvx_vqf16_convert_vuh(vxh);
        qy += 64;
    }
    if (left_over > 0) {

        vx = *(HVX_Vector *) x;
        x += VLEN;
        vxh_vp = Q6_Wuh_vunpack_Vub(vx);
        vxl = Q6_V_lo_W(vxh_vp);
        // Convert unsigned 16-bit integer to qf16
        vout = qhmath_hvx_vqf16_convert_vuh(vxl);

        if(left_over > 64) {

            Q6_V_vmem_R(qy) = vout;
            qy += 64;
            vxl = Q6_V_hi_W(vxh_vp);
            // Convert unsigned 16-bit integer to qf16
            vout = qhmath_hvx_vqf16_convert_vuh(vxl);


        }

        //hvx_printi(" qf32 ", zl_norm_mantissa, 0);
        vstu_variable( (void *) qy, left_over * size_cnt, vout);

        qy += left_over;
     }
     /* Return 0 on Success! */
     return 0;
}

#endif // __HVX_ARCH__ >= 68
