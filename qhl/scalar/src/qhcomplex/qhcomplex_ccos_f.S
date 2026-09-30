/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

.p2align 2
.p2align 4,,15
.global qhcomplex_ccos_f
.type qhcomplex_ccos_f, @function

/*============================================================================*/

#define Re r0
#define Im r1

qhcomplex_ccos_f:
{
  Re = togglebit(Im,#31)
  Im = Re
  jump qhcomplex_ccosh_f
}
    .size qhcomplex_ccos_f, .-qhcomplex_ccos_f
