/**=============================================================================
@file
  qhmath_hvx_ahf_convert_soft_asf.c

@brief
    Convert  IEEE float to IEEE half float format using HVX instructions
    Function: float -> half float

    Function takes an input array of IEEE float values and convert them to
    IEEE half float and store in an output array of IEEE half float.

Copyright (c) 2020 - 2021 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#if __HVX_ARCH__ >= 68

#include "qhmath_hvx.h"
#include "hvx_internal.h"
#include "qhmath_hvx_convert.h"
#include <hexagon_types.h>
#include <stddef.h>

/**
 * @brief       Convert input data array from IEEE float format to IEEE half float.
 * @param[in]   input   VLEN byte-aligned Input array of elements in float format.
 * @param[out]  output  VLEN byte-aligned Output array of elements in half float format.
 * @param[in]   length  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */

int32_t qhmath_hvx_ahf_convert_soft_asf (float * x,
                                    __fp16 * y,                  //quantized output
                                    uint32_t npoints) {
    int i;
    HVX_Vector vxl_sf, vxh_sf, vout;

    int left_over = (npoints & 63);
    int vect_cnt = npoints - left_over;
    int size_cnt = sizeof(qf16_t);
    /* Check input arguments. Return error if any arguments are invalid */
    if ((x == 0) || (y == 0) || (npoints == 0)) {
        return -1;
    }
    /* Assume input and output pointers are vector-aligned */
    if ( (( ((uintptr_t) x) & (VLEN-1)) != 0) || (( ((uintptr_t) y) & (VLEN-1)) != 0) ) {
        return -1;
    }
    /* Handle the size perfectly fitting into a vector */
    for(i = 0; i < vect_cnt; i += 64) {

        vxl_sf = *(HVX_Vector *) x;
        x += 32;
        vxh_sf = *(HVX_Vector *) x;
        x += 32;
        // Convert float to half float
        vout = qhmath_hvx_vhf_convert_sat_soft_vsf(Q6_W_vcombine_VV(vxh_sf, vxl_sf));

        Q6_V_vmem_R(y) = vout;
        y += 64;
     }
     if (left_over > 0) {

        vxl_sf = *(HVX_Vector *) x;
        x += 32;
        vxh_sf = *(HVX_Vector *) x;
        x += 32;

        // Convert float to half float
        vout = qhmath_hvx_vhf_convert_sat_soft_vsf(Q6_W_vcombine_VV(vxh_sf, vxl_sf));

        vstu_variable( (void *) y, left_over * size_cnt, vout);

        y += left_over;
     }
    /* Return 0 on Success! */
     return 0;
}

#endif // __HVX_ARCH__ >= 68
