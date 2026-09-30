/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

    .p2align 2
    .p2align 4,,15
    .global qhmath_abs_f
    .type qhmath_abs_f, @function

/*============================================================================*/

qhmath_abs_f:
{
    r0 = extractu(r0,#0x1f,#0x0)
    jumpr r31
}
    .size qhmath_abs_f, .-qhmath_abs_f
