/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

.p2align 2
.p2align 4,,15
.global qhcomplex_csin_f
.type qhcomplex_csin_f, @function

/*============================================================================*/

#define Re r0
#define Im r1

qhcomplex_csin_f:
{
    allocframe(#0)
    Re = togglebit(Im,#31)
    Im = Re
    call qhcomplex_csinh_f
}
{
    Re = Im
    Im = togglebit(Re,#31)
    dealloc_return
}
    .size qhcomplex_csin_f, .-qhcomplex_csin_f
