/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

    .p2align 2
    .p2align 4,,15
    .global qhmath_sinh_f
    .type qhmath_sinh_f, @function

/*============================================================================*/

#define   h         r17
#define   x         r0
#define   signx     r3:2
#define   sign      r3
#define   absx      r2
#define   w         r2
#define   one       r16
#define   SCALE     0x7A000000
#define   KLN2      0xC322E3BC
#define   LOGMAX_M1 0x42b17216
#define   ONEM1     0x3f7fffff
#define   SMALLRM1  0x397fffff

/*============================================================================*/

qhmath_sinh_f:
{
    allocframe(#8)
    memd(sp+#-16) = r17:16
    signx = bitsplit(x, #31)
    h = sfmake(#320):pos
}
{
    h |= asl(sign, #31)
    p0 = cmp.gtu(w,##LOGMAX_M1)
    if (p0.new) jump:nt .L_range0
}
{
    p0 = cmp.gtu(w,##SMALLRM1)
    if (!p0.new) jump:nt .L_range1
}
{
    r0 = absx;
    r16 = absx                                 // prevent absx from being clobbered
    call expm1f
}
{
    one = sfmake(#384):pos
    p0 = cmp.gtu(r16,##ONEM1)
    if (!p0.new) jump:t .L_range2
}
{
    r16 = r0                                   // prevent expm1f result from being clobbered
    r1 = sfadd(r0, one)
    call qhmath_div_f
}
{
    r2 = sfadd(r16,r0)
    jump .L_ret
}
    .falign
.L_range2:
{
    r2 = r0
    r0 = sfmpy(r0,r0)
    r1 = sfadd(r0,one)
}
{
    r16 = sfadd(r2,r2)
    call qhmath_div_f
}
{
    r2 = sfsub(r16,r0)
    jump .L_ret
}
    .falign
.L_range1:
{
    r0 = absx;
    r16 = x                                    // prevent x from being clobbered
    call expm1f
}
{
    r0 = r16
    r17:16 = memd(sp+#0)
    dealloc_return
}
    .falign
.L_range0:
{
    r17 = sfadd(h,h)
    r1 = ##KLN2
}
{
    r0 = sfadd(absx,r1)
    r16 = ##SCALE
    call qhmath_exp_f
}
{
    r2 = sfmpy(r0,r16)
    r17 = sfmpy(h,r16)
}
    .falign
.L_ret:
{
    r0 = sfmpy(r17,r2)
    r17:16 = memd(sp+#0)
    dealloc_return
}
    .size qhmath_sinh_f, .-qhmath_sinh_f
