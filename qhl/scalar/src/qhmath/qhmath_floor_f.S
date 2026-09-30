/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

    .p2align 2
    .p2align 4,,15
    .global qhmath_floor_f
    .type qhmath_floor_f, @function

/*============================================================================*/

#define  x            r0
#define  e            r1
#define  m            r2
#define  inexact      r3
#define  INEXACT_VAL  0x7B800000
#define  MMASK_H      0x7F
#define  MMASK_L      0xFFFF
#define  MONE         0xBF800000

/*============================================================================*/

qhmath_floor_f:
{
    e = extractu(x,#8,#23)
    inexact = ##INEXACT_VAL
    m.l = #MMASK_L
}
{
    m.h = #MMASK_H
    p0 = cmp.gtu(e,#149)
    if (p0.new) jumpr:t r31
    if (!p0.new) e = add(e,#-127)
}
{
    m = lsr(m,e)
    p0 = cmp.gt(e,#-1)
    if (!p0.new) jump:t .L_neg_exp
}
{
    p0 = bitsclr(m,x)
    if (p0.new) jumpr:nt r31
}
{
    inexact = sfadd(x,inexact)         // FORCE_EVAL(x + 0x1p120f)
    p0 = cmp.gt(x,#-1)
    if (!p0.new) x = add(x,m)
}
{
    x = and(x,~m)
    jumpr r31
}
    .falign
.L_neg_exp:
{
    inexact = sfadd(x,inexact)         // FORCE_EVAL(x + 0x1p120f)
    p0 = cmp.gt(x,#-1)
    if (p0.new) x = #0
    if (p0.new) jumpr:nt r31
}
{
    p0 = sfclass(x,#1)
    if (!p0.new) x = ##MONE
    jumpr r31
}
    .size qhmath_floor_f, .-qhmath_floor_f
