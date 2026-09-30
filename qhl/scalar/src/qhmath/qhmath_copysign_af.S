/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

    .p2align 2
    .p2align 4,,15
    .global qhmath_copysign_af
    .type qhmath_copysign_af, @function

/*============================================================================*/

#define input           r0
#define output          r1
#define size_arr        r2
#define new_sign        r3

#define in_dw           r5:4
#define in_1            r5
#define in_0            r4

#define out_dw          r7:6
#define out_1           r7
#define out_0           r6

#define odd_cond        p2

#define return_reg      r0

/*============================================================================*/

qhmath_copysign_af:
{
    p0 = cmp.gtu(size_arr,#0)
    p0 = cmp.gtu(input,#0)
    p0 = cmp.gtu(output,#0)
    if (!p0.new) jump:nt .L_input_error
}
{
    odd_cond = tstbit(size_arr, #0)
    size_arr = lsr(size_arr, #1)
}
{
    p1 = cmp.gt(size_arr, #0)
    if (!p1.new) jump:nt .L_odd_member

    out_dw = combine(new_sign,new_sign)

    p3 = sp2loop0(.L_loop,size_arr)
}
    .falign
.L_loop:
{
    if (p3) memd(output++#8) = out_dw

    in_dw = memd(input++#8)

    out_1 = insert(in_1,#0x1f,#0x0)
    out_0 = insert(in_0,#0x1f,#0x0)
}:endloop0
    .falign
.L_cleanup:
{
    p0 = cmp.eq(size_arr, #1)
    if (!p0.new) memd(output++#8) = out_dw

    out_1 = insert(in_1,#0x1f,#0x0)
    out_0 = insert(in_0,#0x1f,#0x0)
}
{
    memd(output++#8) = out_dw
}
    .falign
.L_odd_member:
{
    return_reg = #0

    if (!odd_cond) jumpr r31

    if (odd_cond) in_0 = memw(input+#0)
}
{
    out_0 = insert(in_0,#0x1f,#0x0)
    memw(output+#0) = out_0.new

    jumpr r31
}
    .falign
.L_input_error:
{
    return_reg = #-1
    jumpr r31
}
    .size qhmath_copysign_af, .-qhmath_copysign_af
