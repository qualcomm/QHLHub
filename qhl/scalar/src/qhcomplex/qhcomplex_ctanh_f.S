/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

.p2align 2
.p2align 4,,15
.global qhcomplex_ctanh_f
.type qhcomplex_ctanh_f, @function

/*============================================================================*/

#define  ONE        0x3f800000
#define  TWO        0x40000000
#define  ELEVENM1   0x412fffff
#define  SIGN_MASK  0x80000000

qhcomplex_ctanh_f:
{
    r17:16 = combine(r1,r0)
    memd(r29+#-16) = r17:16
    allocframe(#16)
}
{
    r2 = clrbit(r0,#31)
    memd(r29+#0) = r19:18
    p0 = sfclass(r0,#7)                        // isfinite(x)
    if (p0.new) jump:t .L_isfinite_y
}
{
    r3 = #0
    p0 = sfclass(r0,#8)                        // isinf(x)
    if (p0.new) jump:nt .L_inf_x
}
{
    p0 = sfcmp.eq(r1,r3)
    if (p0.new) jump:nt .L_ret
}
{
    r1 = sfmpy(r0,r1)
    jump .L_ret
}
.falign
.L_inf_x:
{
    p0 = sfclass(r1,#8)                        // isinf(y)
    if (p0.new) jump:t .L_inf_y
    r16 = add(r0,##-TWO)
}
{
    r0 = r1
    call qhmath_sin_f
}
{
    call qhmath_cos_f
    r18 = r0
    r0 = r17
}
{
    r1 = sfmpy(r18,r0)
}
.falign
.L_inf_y:
{
    r1 = and(r1,##SIGN_MASK)
    jump .L_ret
}
.falign
.L_isfinite_y:
{
    r1 = sfsub(r17,r17)
    p0 = sfclass(r1,#7)                        // isfinite(y)
    if (p0.new) jump:t .L_finite_y
}
{
    p0 = cmp.eq(r2,#0)
    if (!p0.new) r16 = r1
    jump .L_ret
}
.falign
.L_finite_y:
{
    p0 = cmp.gtu(r2,##ELEVENM1)
    if (!p0.new) jump:t .L_smaller_range
}
{
    call qhmath_exp_f
    r0 = setbit(r0,#31)
}
{
    call qhmath_sin_f
    r18 = r0
    r0 = r17
    r19 = sfmake(#512):pos                     // 4.0
}
{
    call qhmath_cos_f
    r19 = sfmpy(r0,r19)
    r0 = r17
    r17 = ##ONE
}
{
    r16 = insert(r17,#31,#0)
    r2 = sfmpy(r19,r0)
}
{
    r2 = sfmpy(r18,r2)
}
{
    r1 = sfmpy(r18,r2)
    jump .L_ret
}
.falign
.L_smaller_range:
{
    r0 = r17
    call qhmath_tan_f
    r18 = sfmake(#384):pos // 1.0
}
{
    r2 = sfmpy(r0,r0)
    r17 = r0
    r0 = r16
}
{
    call qhmath_sinh_f
    r19 = sfadd(r2,r18)
}
{
    r2 = sfmpy(r0,r0)
    r16 = r0
}
{
    call qhmath_sqrt_f
    r0 = sfadd(r2,r18)
}
{
    r2 = sfmpy(r16,r19)
    r3 = sfmpy(r19,r0)
}
{
    r2 = sfmpy(r16,r2)
    r0 = sfmpy(r16,r3)
}
{
    r18 = sfadd(r2,r18)
}
{
    call qhmath_div_f
    r1 = r18
}
{
    call qhmath_div_f
    r16 = r0
    r1:0 = combine(r18,r17)
}
{
    r1 = r0
}
.falign
.L_ret:
{
    r0 = r16
    r17:16 = memd(r29+#8)
    r19:18 = memd(r29+#0)
}
{
    dealloc_return
}
    .size  qhcomplex_ctanh_f, .-qhcomplex_ctanh_f
