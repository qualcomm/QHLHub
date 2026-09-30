/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/*============================================================================*/

    .p2align 2
    .p2align 4,,15
    .global qhmath_exp_h
    .type qhmath_exp_h, @function

/*============================================================================*/

#define R_LN2_Q30      1549082005 // 1/ln(2) in Q30 format

/*============================================================================*/

qhmath_exp_h:
{
    r1 = ##R_LN2_Q30
    r0 = asl(r0, #2)
    allocframe(#8)
}
{
    memw(sp+#0) = r16
    r16 = r0
    r0 = mpy(r1, r0) // [x = (int16_t)((uint64)(x * R_LN2_Q30) >> 32);]
    call qhmath_exp2_h
}
{
    p0 = cmp.gt(r16, #39683) // Check whether the input greater than 4.8441870 in
                             // floating-point format
    r16 = memw(sp+#0)
    if (p0.new) r0 = #-1     // If the input overflows, set saturation to output
}
{
    dealloc_return
}
    .size    qhmath_exp_h, .-qhmath_exp_h
