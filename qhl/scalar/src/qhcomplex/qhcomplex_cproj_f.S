/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

.p2align 2
.p2align 4,,15
.global qhcomplex_cproj_f
.type qhcomplex_cproj_f, @function

/*============================================================================*/

#define  real       r0
#define  imag       r1
#define  mask       r2
#define  INF_VAL    0x7F800000
#define  SIGN_MASK  0x80000000

qhcomplex_cproj_f:
{
    p0 = sfclass(real, #23)
    p0 = sfclass(imag, #23)
    mask = #SIGN_MASK
}
{
    if (!p0) r0 = #INF_VAL
    if (!p0) r1 = and(imag, mask)
    jumpr r31
}
    .size  qhcomplex_cproj_f, .-qhcomplex_cproj_f
