
/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_auw_convert_aqf32.c

@brief
    Convert qfloat32 values to unsigned 32-bit integers using HVX instructions
    Function: qf32 -> uint32

    Function takes an input array of qflaot32 values  and convert them to
    an output array of unsigned int32 values.

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include "qhmath_hvx.h"
#include "hvx_internal.h"
#include "qhmath_hvx_convert.h"
#include <hexagon_types.h>
#include <stddef.h>



 /**
 * @brief       Convert input data array from Qualcomm 32-bit float (qf32) format to uint32_t.
 * @param[in]   input   VLEN byte-aligned Input array of elements in qf32 format.
 * @param[out]  output  VLEN byte-aligned Output array of elements in uint32_t format.
 * @param[in]   length  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */

int32_t qhmath_hvx_auw_convert_aqf32 (qf32_t * x,
                                  uint32_t * qy,
                                  uint32_t n) {
    int i;
    HVX_Vector vxl,reql;
    int left_over = (n & 31);
    int vect_cnt = n - left_over;
    int size_cnt = sizeof(uint32_t);
    /* Check input arguments. Return error if any arguments are invalid */
    if ((x == 0) || (qy == 0) || (n == 0)) {
        return -1;
    }
    /* Assume input and output pointers are vector-aligned */
    if ( (( ((uintptr_t) x) & (VLEN-1)) != 0) || (( ((uintptr_t) qy) & (VLEN-1)) != 0) ) {
        return -1;
    }
    for(i = 0; i < vect_cnt; i += 32) {
        vxl = *(HVX_Vector *) x;
        x += 32;
        // Convert qf32 to 32-bit integer
        reql = qhmath_hvx_vuw_convert_vqf32(vxl);

        Q6_V_vmem_R(qy) = reql;
        qy += 32;
    }
    if(left_over > 0) {

        vxl = *(HVX_Vector *) x;
        x += 32;
        // Convert qf32 to 32-bit integer
        reql = qhmath_hvx_vuw_convert_vqf32(vxl);

        vstu_variable( (void *) qy, left_over * size_cnt, reql);

        qy += left_over;
    }
    /* Return 0 on Success! */
    return 0;
}
#endif // __HVX_ARCH__ >= 68
