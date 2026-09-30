/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

.p2align 2
.p2align 4,,15
.global qhcomplex_cabs_f
.type qhcomplex_cabs_f, @function

/*============================================================================*/

qhcomplex_cabs_f:
{
    jump qhmath_hypot_f
}
    .size qhcomplex_cabs_f, .-qhcomplex_cabs_f
