/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

    .p2align 2
    .p2align 4,,15
    .global qhmath_abs_h
    .type qhmath_abs_h, @function

/*============================================================================*/

qhmath_abs_h:
{
    r0 = zxth(r0)
}
{
    r1:0 = vabsh(r1:0):sat
    jumpr r31
}
    .size qhmath_abs_h, .-qhmath_abs_h
