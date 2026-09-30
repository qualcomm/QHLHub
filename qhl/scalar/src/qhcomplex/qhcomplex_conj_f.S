/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

.p2align 2
.p2align 4,,15
.global qhcomplex_conj_f
.type qhcomplex_conj_f, @function

/*============================================================================*/

#define  imag  r1

qhcomplex_conj_f:
{
    r1 = togglebit(imag,#31)
    jumpr r31
}
    .size qhcomplex_conj_f, .-qhcomplex_conj_f
