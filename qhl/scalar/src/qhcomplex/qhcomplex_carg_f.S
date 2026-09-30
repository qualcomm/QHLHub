/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

.p2align 2
.p2align 4,,15
.global qhcomplex_carg_f
.type qhcomplex_carg_f, @function

/*============================================================================*/

#define  real  r0
#define  imag  r1

qhcomplex_carg_f:
{
    r1:0 = combine(real,imag)
    jump qhmath_atan2_f
}
    .size qhcomplex_carg_f, .-qhcomplex_carg_f
