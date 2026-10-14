/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_auh_convert_aqf32.c

@brief
    Convert qfloat32 values to unsigned 16-bit integers using HVX instructions
    Function: qf32 -> uint16

    Function takes an input array of qflaot32 values  and convert them to
    an output array of unsigned int16 values.

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include "qhmath_hvx.h"
#include "hvx_internal.h"
#include "qhmath_hvx_convert.h"
#include <hexagon_types.h>
#include <stddef.h>



/**
 * @brief       Convert input data array from Qualcomm 32-bit float (qf32) format to uint16_t.
 * @param[in]   input   VLEN byte-aligned Input array of elements in qf32 format.
 * @param[out]  output  VLEN byte-aligned Output array of elements in uint16_t format.
 * @param[in]   length  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */


int32_t  qhmath_hvx_auh_convert_aqf32 (qf32_t * x,
                                   uint16_t * qy,
                                   uint32_t n) {
    int i;
    HVX_Vector vxl, vxh, reqh, reql;
    int left_over = (n & 63);
    int vect_cnt = n - left_over;
    int size_fac = sizeof(int16_t);
    /* Check input arguments. Return error if any arguments are invalid */
    if ((x == 0) || (qy == 0) || (n == 0)) {
        return -1;
    }
    /* Assume input and output pointers are vector-aligned */
    if ( (( ((uintptr_t) x) & (VLEN-1)) != 0) || (( ((uintptr_t) qy) & (VLEN-1)) != 0) ) {
        return -1;
    }

    /* Handle length up to a  multiple of 64 */
    for(i =0; i < vect_cnt; i += 64) {

        vxl = *(HVX_Vector *) x ;
        x += 32;
        // Convert qf32 to 32-bit integer
        reql = qhmath_hvx_vuw_convert_vqf32(vxl);

        vxh = *(HVX_Vector *) x ;
        x += 32;
        // Convert qf32 to 32-bit integer
        reqh = qhmath_hvx_vuw_convert_vqf32(vxh);

        reql = Q6_Vuh_vpack_VwVw_sat(reqh, reql);
        Q6_V_vmem_R(qy) = reql;
        qy += 64;
    }
    /* Handle Left Over Size(< 64) */
    if(left_over > 32) {

        vxl = *(HVX_Vector *) x ;
        x += 32;
        // Convert qf32 to 32-bit integer
        reql = qhmath_hvx_vuw_convert_vqf32(vxl);
        vxh = *(HVX_Vector *) x ;
        x += 32;
        // Convert qf32 to 32-bit integer
        reqh = qhmath_hvx_vuw_convert_vqf32(vxh);

        reql = Q6_Vuh_vpack_VwVw_sat(reqh, reql);

        vstu_variable( (void *) qy, left_over * size_fac, reql);
        qy += left_over;

    } else if ( (left_over != 0) && (left_over <= 32) ) {

        vxl = *(HVX_Vector *) x ;
        x += 32;
        // Convert qf32 to 32-bit integer
        reql = qhmath_hvx_vuw_convert_vqf32(vxl);

        reqh = Q6_Vuh_vpack_VwVw_sat(reql, reql);
        vstu_variable( (void *) qy, left_over * size_fac, reqh);
        qy += left_over;

    }
    /* Return 0 on Success! */
    return 0;
}
#endif // __HVX_ARCH__ >= 68
