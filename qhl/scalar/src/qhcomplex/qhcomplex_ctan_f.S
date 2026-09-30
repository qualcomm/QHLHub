/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

.p2align 2
.p2align 4,,15
.global qhcomplex_ctan_f
.type qhcomplex_ctan_f, @function

/*============================================================================*/

#define  real   r0
#define  imag   r1

qhcomplex_ctan_f:
{
    real = togglebit(imag,#31)
    imag = real
    allocframe(#0)
}
{
    call qhcomplex_ctanh_f
}
{
    r0 = r1
    r1 = togglebit(r0,#31)
    dealloc_return
}
    .size  qhcomplex_ctan_f, .-qhcomplex_ctan_f
