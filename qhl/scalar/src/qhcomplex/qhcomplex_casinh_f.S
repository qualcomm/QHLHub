/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

.p2align 2
.p2align 4,,15
.global qhcomplex_casinh_f
.type qhcomplex_casinh_f, @function

/*============================================================================*/

qhcomplex_casinh_f:
{
    r0 = togglebit(r1,#31)
    r1 = r0
    allocframe(#0)
    call qhcomplex_casin_f
}
{
    r1 = togglebit(r0,#31)
    r0 = r1
    dealloc_return
}
    .size  qhcomplex_casinh_f, .-qhcomplex_casinh_f
