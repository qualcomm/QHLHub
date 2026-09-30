/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

    .p2align 2
    .p2align 4,,15
    .global qhmath_copysign_f
    .type qhmath_copysign_f, @function

/*============================================================================*/

qhmath_copysign_f:
{
    r1 = insert(r0,#0x1f,#0x0)
}
{
    r0 = r1;
    jumpr r31
}
    .size qhmath_copysign_f, .-qhmath_copysign_f
