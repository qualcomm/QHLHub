/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

.p2align 2
.p2align 4,,15
.global qhcomplex_cexp_f
.type qhcomplex_cexp_f, @function

/*============================================================================*/

#define nan     0x7FFFFFFF
#define one     0x3F800000
#define inf     0x7F800000
#define inf_1   0x7F7FFFFF
#define c1      0x7F000000

qhcomplex_cexp_f:
{
    r2 = ##nan
    memd(r29+#-16) = r17:16
    allocframe(#24)
}
{
    r17:16 = combine(r1,r0)
}
{
    p0 = !bitsclr(r17,r2)
    if (!p0.new) jump:nt .L_y0
    memd(r29+#8) = r19:18
    memd(r29+#0) = r21:20
}
{
    p0 = !bitsclr(r16,r2)
    if (!p0.new) r0 = add(r17,#0)
    if (!p0.new) jump:nt .L_x0
}
{
    r2 = clrbit(r17,#31)
    r1 = clrbit(r16,#31)
}
{
    p0 = cmp.gtu(r2,##inf_1)
    if (!p0.new) jump:t .L_overflow
}
{
    p0 = cmp.eq(r1,##inf)                      // INF
    if (!p0.new) jump:nt .L_inf
}
{
    r2 = sfsub(r17,r17)
    p0 = cmp.gt(r16,#-1)
    if (!p0.new) r16 = #0
}
{
    r17 = mux(p0,r2,#0)
    jump .L_end
}
.falign
.L_y0:                                         //L_y0 handling e^(x + I0) = exp(x) + I 0
{
    call qhmath_exp_f
    r0 = r16
}
{
    r16 = r0
    jump .L_end
}
.falign
.L_x0:                                         //L_x0 handling e^(0 + I y) = cos(y) + I sin(y)
{
    call qhmath_cos_f
}
{
    call qhmath_sin_f
    r16 = r0
    r0 = r17
}
{
    r17 = r0
    jump .L_end
}
.falign
.L_overflow:
{
    r2 = add(r16,##-1118925336)
}
{
    p0 = cmp.gtu(r2,##9342556)
    if (p0.new) r0 = add(r16,#0)
    if (p0.new) jump:t .L_regular
}
{
    r2 = ##-1021123652                         // - kln2 / k = 235
    r18 = ##c1
}
{
    call qhmath_exp_f
    r0 = sfadd(r16,r2)                         // exp_x = expf(expf - kln2)
}
{
    r18 = insert(r0,#23,#0)
    r0 = add(##-19,lsr(r0,#23))
}
{
    r2 = r0
}
{
    r2 += lsr(r0,#31)
}
{
    r19 = asr(r2,#1)
}
{
    r19 = add(##one,asl(r19,#23))
    r20 = sub(r0,r19)
    r0 = r17
}
{
    r19 = sfmpy(r19,r18)
    r20 = add(##one,asl(r20,#23))
}
{
    r19 = sfmpy(r20,r19)
}
{
    call qhmath_cos_f
}
{
    r16 = sfmpy(r0,r19)
    r0 = r17
}
{
    call qhmath_sin_f
}
{
    r17 = sfmpy(r0,r19)
}
{
    jump .L_end
}
.falign
.L_inf:                                        // cexp(finite|NaN +- I Inf|NaN) = NaN + I NaN
{
    r16 = sfsub(r17,r17)
}
{
    r17 = r16
    jump .L_end
}
.falign
.L_regular:                                    // regular case e^x * cosf(y) + I * e^x * sin(y)
{
    call qhmath_exp_f
}
{
    call qhmath_cos_f
    r18 = r0
    r0 = r17
}
{
    call qhmath_sin_f
    r16 = sfmpy(r18,r0)
    r0 = r17
}
{
    r17 = sfmpy(r18,r0)
}
.falign
.L_end:                                        //Prepare complex output
{                                              // return r16 - r21 to previous state
    r1:0 = combine(r17,r16)
    r17:16 = memd(r29+#16)
    r19:18 = memd(r29+#8)
}
{
    r21:20 = memd(r29+#0)
    dealloc_return
}
    .size qhcomplex_cexp_f, .-qhcomplex_cexp_f
