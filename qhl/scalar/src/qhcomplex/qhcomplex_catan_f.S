/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

.p2align 2
.p2align 4,,15
.global qhcomplex_catan_f
.type qhcomplex_catan_f, @function

/*============================================================================*/

qhcomplex_catan_f:
{
    jump catanf
}
    .size qhcomplex_catan_f, .-qhcomplex_catan_f
