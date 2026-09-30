/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

    .p2align 2
    .p2align 4,,15
    .global qhmath_modexp_f
    .type qhmath_modexp_f, @function

/*============================================================================*/

qhmath_modexp_f:
{
    r2 = add(r1, #0x7F)
}
{
    r0 = insert(r2, #8, #23)
    jumpr r31
}
    .size qhmath_modexp_f, .-qhmath_modexp_f
