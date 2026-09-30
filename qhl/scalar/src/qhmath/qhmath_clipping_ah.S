/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

    .p2align 2
    .p2align 4,,15
    .global qhmath_clipping_ah
    .type qhmath_clipping_ah, @function

/*============================================================================*/

#define input               r0
#define output              r1
#define size_arr            r2
#define lowest              r3
#define highest             r4
//----------------------------
#define lo_w                r2
#define lo_dw               r3:2                    // lowest              r3

#define hi_w                r4
#define hi_dw               r5:4                    // highest             r4

#define scalar_loop_cnt     r6
#define vector_loop_cnt     r7
#define loop_cnts           r7:6

#define in_w                r8
#define in_dw               r9:8

#define out_w               r10
#define out_dw              r11:10

#define out_dw1             r13:12
//----------------------------
#define ret_val             r0

/*============================================================================*/

qhmath_clipping_ah:
{
    p0 = !cmp.eq(input, #0)
    p0 = !cmp.eq(output, #0)
    p0 = cmp.gtu(size_arr, #0)
    p0 = cmp.gt(highest, lowest)
    if (!p0.new) jump:nt .L_input_error
}
{
    loop_cnts = bitsplit(size_arr, #2)         // vector_loop_cnt = size_arr / 4
                                               // scalar_loop_cnt = size_arr % 4

    lo_w = combine(lowest.l, lowest.l)         // create comparation vector
    hi_w = combine(highest.l, highest.l)

    p0 = cmp.gt(size_arr, #3)
    if (!p0.new) jump:nt .L_SCALAR
}
{
    p1 = cmp.gt(vector_loop_cnt, #1)           // >= 8
    p2 = cmp.gt(vector_loop_cnt, #2)           // >= 12

    vector_loop_cnt = add(vector_loop_cnt, #-1)
}
{
    if (p1) in_dw = memd(input++#8)

    lo_dw = combine(lo_w, lo_w)
    hi_dw = combine(hi_w, hi_w)

    p3 = sp2loop0(.L_LOOP_VECTOR, vector_loop_cnt)
}

    .falign
.L_LOOP_VECTOR:
{
    if (p3) memd(output++#8) = out_dw
    in_dw = memd(input++#8)
    out_dw1 = vminh(in_dw, hi_dw)
    out_dw = vmaxh(out_dw1, lo_dw)
}:endloop0

    .falign
.L_cleanup:
{
    if (p2) memd(output++#8) = out_dw

    out_dw1 = vminh(in_dw, hi_dw)
    out_dw = vmaxh(out_dw1, lo_dw)
}
{
    if (p1) memd(output++#8) = out_dw

    out_dw = vmaxh(out_dw1, lo_dw)
}
{
    memd(output++#8) = out_dw

    p0 = cmp.eq(scalar_loop_cnt, #0)           // exit
    if (p0.new) r0 = #0
    if (p0.new) jumpr:t r31
}

    .falign
.L_SCALAR:
{
    p0 = cmp.gt(scalar_loop_cnt, #1)
    p1 = cmp.gt(scalar_loop_cnt, #2)

    in_w = memh(input++#2)
}
{
    if (p0) in_w = memh(input++#2)

    out_dw1 = vminh(in_dw, hi_dw)
}
{
    if (p1) in_w = memh(input++#2)

    out_dw1 = vminh(in_dw, hi_dw)
    out_dw = vmaxh(out_dw1, lo_dw)
}
{
    memh(output++#2) = out_w

    out_dw1 = vminh(in_dw, hi_dw)
    out_dw = vmaxh(out_dw1, lo_dw)

    if (!p0) jump:nt .L_RETURN_OK              // no XTYPE slot for jumpr r31
}
{
    memh(output++#2) = out_w

    out_dw1 = vminh(in_dw, hi_dw)
    out_dw = vmaxh(out_dw1, lo_dw)

    if (!p1) jump:nt .L_RETURN_OK              // no XTYPE slot for jumpr r31
}
{
    memh(output++#2) = out_w
}

    .falign
.L_RETURN_OK:
{
    r0 = #0
    jumpr r31
}

    .falign
.L_input_error:
{
    ret_val = #-1
    jumpr r31
}
    .size  qhmath_clipping_ah, .-qhmath_clipping_ah
