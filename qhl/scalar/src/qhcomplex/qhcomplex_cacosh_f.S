/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

.p2align 2
.p2align 4,,15
.global qhcomplex_cacosh_f
.type qhcomplex_cacosh_f, @function

/*============================================================================*/

#define Re_cacos r0
#define Im_cacos r1
#define Re_ r0
#define Im_ r1

qhcomplex_cacosh_f:
{
    call qhcomplex_cacos_f
    allocframe(#0)
}
{
    Re_ = togglebit(Im_cacos,#31)
    Im_ = Re_cacos
    dealloc_return
}
    .size   qhcomplex_cacosh_f, .-qhcomplex_cacosh_f
