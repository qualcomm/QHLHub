/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_ab_convert_aqf32.c

@brief
    Convert qfloat32 values to 8-bit integers using HVX instructions
    Function: qf32 -> int8

    Function takes an input array of qflaot32 values  and convert them to
    an output array of int8 values.

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include "qhmath_hvx.h"
#include "hvx_internal.h"
#include "qhmath_hvx_convert.h"
#include <hexagon_types.h>
#include <stddef.h>


/**
 * @brief       Convert input data array from Qualcomm 32-bit float (qf32) format to int8_t.
 * @param[in]   input   VLEN byte-aligned Input array of elements in qf32 format.
 * @param[out]  output  VLEN byte-aligned Output array of elements in int8_t format.
 * @param[in]   length  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */

int32_t qhmath_hvx_ab_convert_aqf32 (qf32_t * x,
                                 int8_t * qy,
                                 uint32_t n) {
    int i;
    HVX_Vector vxl, vxh, reqh_w, reql_w, reql_h, reqh_h, req_b;

    int left_over = (n & (VLEN-1));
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
        x += 32;
        // Convert qf32 to  32-bit integer
        reql_w = qhmath_hvx_vw_convert_vqf32(vxl);

        vxh = *(HVX_Vector *) x ;
        x += 32;
        // Convert qf32 to  32-bit integer
        reqh_w = qhmath_hvx_vw_convert_vqf32(vxh);

        reql_h = Q6_Vh_vpack_VwVw_sat(reqh_w, reql_w);

        vxl = *(HVX_Vector *) x ;
        x += 32;
        // Convert qf32 to  32-bit integer
        reql_w = qhmath_hvx_vw_convert_vqf32(vxl);

        vxh = *(HVX_Vector *) x ;
        x += 32;
        // Convert qf32 to  32-bit integer
        reqh_w = qhmath_hvx_vw_convert_vqf32(vxh);

        reqh_h = Q6_Vh_vpack_VwVw_sat(reqh_w, reql_w);
        req_b = Q6_Vb_vpack_VhVh_sat(reqh_h, reql_h);


        Q6_V_vmem_R(qy) = req_b;
        qy += VLEN;
    }
    /* Handle left over size > 96 and < VLEN*/
    if (left_over > 96) {
        vxl = *(HVX_Vector *) x ;
        x += 32;
        reql_w = qhmath_hvx_vw_convert_vqf32(vxl);

        vxh = *(HVX_Vector *) x ;
        x += 32;
        reqh_w = qhmath_hvx_vw_convert_vqf32(vxh);

        reql_h = Q6_Vh_vpack_VwVw_sat(reqh_w, reql_w);

        vxl = *(HVX_Vector *) x ;
        x += 32;
        reql_w = qhmath_hvx_vw_convert_vqf32(vxl);

        vxh = *(HVX_Vector *) x ;
        x += 32;
        reqh_w = qhmath_hvx_vw_convert_vqf32(vxh);

        reqh_h = Q6_Vh_vpack_VwVw_sat(reqh_w, reql_w);


        req_b = Q6_Vb_vpack_VhVh_sat(reqh_h, reql_h);

        vstu_variable( (void *) qy, left_over, req_b);
        qy += left_over;

    } else if( (left_over > 64) && (left_over <= 96)) {
        /* Handle the left over size > 64 and <= 96 */
        vxl = *(HVX_Vector *) x ;
        x += 32;
        reql_w = qhmath_hvx_vw_convert_vqf32(vxl);

        vxh = *(HVX_Vector *) x ;
        x += 32;
        reqh_w = qhmath_hvx_vw_convert_vqf32(vxh);

        reql_h = Q6_Vh_vpack_VwVw_sat(reqh_w, reql_w);

        vxl = *(HVX_Vector *) x ;
        x += 32;
        reql_w = qhmath_hvx_vw_convert_vqf32(vxl);


        reqh_h = Q6_Vh_vpack_VwVw_sat(reql_w, reql_w);


        req_b = Q6_Vb_vpack_VhVh_sat(reqh_h, reql_h);

        vstu_variable( (void *) qy, left_over, req_b);
        qy += left_over;

    } else if ( (left_over > 32) && (left_over <= 64) ) {

        /* Handle the left over size > 32 and <=64*/
        vxl = *(HVX_Vector *) x ;
        x += 32;
        reql_w = qhmath_hvx_vw_convert_vqf32(vxl);

        vxh = *(HVX_Vector *) x ;
        x += 32;
        reqh_w = qhmath_hvx_vw_convert_vqf32(vxh);

        reql_h = Q6_Vh_vpack_VwVw_sat(reqh_w, reql_w);


        req_b = Q6_Vb_vpack_VhVh_sat(reql_h, reql_h);

        vstu_variable( (void *) qy, left_over, req_b);
        qy += left_over;

    } else if ( (left_over > 0) && (left_over <= 32)  ) {
        /* Handle the left over size <=32 */
        vxl = *(HVX_Vector *) x ;
        x += 32;
        reql_w = qhmath_hvx_vw_convert_vqf32(vxl);

        reql_h = Q6_Vh_vpack_VwVw_sat(reql_w, reql_w);

        req_b = Q6_Vb_vpack_VhVh_sat(reql_h, reql_h);

        vstu_variable( (void *) qy, left_over, req_b);
        qy += left_over;
    }
    /* Return 0 on Success */
    return 0;
}
#endif // __HVX_ARCH__ >= 68
