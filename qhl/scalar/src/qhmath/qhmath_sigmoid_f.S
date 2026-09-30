/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

    .p2align 2
    .p2align 4,,15
    .global qhmath_sigmoid_f
    .type qhmath_sigmoid_f, @function

/*============================================================================*/

qhmath_sigmoid_f:
{
    allocframe(#8)
    r0 = togglebit(r0,#31)             // Create -x by toggling sign bit
    call qhmath_exp_f
}
{
    r2 = sfmake(#384):pos
}
{
    call qhmath_div_f
    r1 = sfadd(r0,r2)
    r0 = r2
}
{
    dealloc_return
}
    .size qhmath_sigmoid_f, .-qhmath_sigmoid_f
