/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_aqf32_convert_aub.c

@brief
    Convert unsigned 8-bit integers to  qfloat32 format using HVX instructions
    Function: uint8 -> qf32

    Function takes an input array of uint8 values and convert them to
    qfloat32 and store in an output array of qfloat32.

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include "qhmath_hvx.h"
#include "hvx_internal.h"
#include "qhmath_hvx_convert.h"
#include <hexagon_types.h>
#include <stddef.h>


 /**
 * @brief       Convert input data array from uint8_t format to Qualcomm 32-bit float (qf32).
 * @param[in]   input   VLEN byte-aligned Input array of elements in uint8_t format.
 * @param[out]  output  VLEN byte-aligned Output array of elements in qf32 format.
 * @param[in]   length  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */

int32_t  qhmath_hvx_aqf32_convert_aub (uint8_t * x,
                                   qf32_t * qy,                  //quantized output
                                   uint32_t npoints) {
    int i;
    HVX_VectorPair  vx_vh, vx_vw;
    HVX_Vector vx, vxh_h, vxl_h, vxh, vxl, vout;

    int left_over = (npoints & (VLEN-1));
    int size_fac = sizeof(qf32_t);
    int vect_cnt = npoints - left_over;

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

        // Zero Extend bytes to half Words
        vx_vh = Q6_Wuh_vunpack_Vub(vx);
        vxl_h = Q6_V_lo_W(vx_vh);
        vxh_h = Q6_V_hi_W(vx_vh);

        // zero Extend half words to Words
        vx_vw = Q6_Wuw_vunpack_Vuh(vxl_h);
        vxl = Q6_V_lo_W(vx_vw);
        vxh = Q6_V_hi_W(vx_vw);
        // Convert unsgined 32-bit integer to qf32
        Q6_V_vmem_R(qy) = qhmath_hvx_vqf32_convert_vuw(vxl);
        qy += 32;
        // Convert unsgined 32-bit integer to qf32
        Q6_V_vmem_R(qy) = qhmath_hvx_vqf32_convert_vuw(vxh);
        qy += 32;

        // Repeat the same process as above for higher 64-bits of input.
        vx_vw = Q6_Wuw_vunpack_Vuh(vxh_h);
        vxl = Q6_V_lo_W(vx_vw);
        vxh = Q6_V_hi_W(vx_vw);

        // Convert unsgined 32-bit integer to qf32
        Q6_V_vmem_R(qy) = qhmath_hvx_vqf32_convert_vuw(vxl);
        qy += 32;
        // Convert unsgined 32-bit integer to qf32
        Q6_V_vmem_R(qy) = qhmath_hvx_vqf32_convert_vuw(vxh);
        qy += 32;


    }
    /*Handle the Remaining Size which doesnt exactly fit in to a vector */
    if (left_over > 0) {
        /*Load the input data*/
        vx = *(HVX_Vector *) x;
        x += left_over;

        vx_vh = Q6_Wuh_vunpack_Vub(vx);
        vxl_h = Q6_V_lo_W(vx_vh);
        vx_vw = Q6_Wuw_vunpack_Vuh(vxl_h);
        vxl = Q6_V_lo_W(vx_vw);
        // Convert unsgined 32-bit integer to qf32
        vout = qhmath_hvx_vqf32_convert_vuw(vxl);
        /* Handles Sizes which are multiples of 32 */
        while (left_over >= 32) {
            // Store the full vector if left_over >= 32
            Q6_V_vmem_R(qy) = vout; qy += 32;
            vx = Q6_V_vror_VR(vx, 0x20);

            vx_vh = Q6_Wuh_vunpack_Vub(vx);
            vxl_h = Q6_V_lo_W(vx_vh);
            vx_vw = Q6_Wuw_vunpack_Vuh(vxl_h);
            vxl = Q6_V_lo_W(vx_vw);

            // Convert unsgined 32-bit integer to qf32
            vout = qhmath_hvx_vqf32_convert_vuw(vxl);

            left_over -=32;

        }
        /* Partial store when left over is < 32 */
        vstu_variable( (void *) qy, left_over * size_fac , vout);
    }
    /* Return 0 on Success! */
    return 0;

}
#endif // __HVX_ARCH__ >= 68
