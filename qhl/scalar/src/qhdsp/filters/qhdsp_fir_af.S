/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_fir_af.S

@brief
    FIR filtering on a bulk of data.

=============================================================================**/

    .file   "qhdsp_fir_af.S"

    .text
    .p2align 2
    .p2align 4,,15
    .globl qhdsp_fir_af
    .type    qhdsp_fir_af, @function

/*============================================================================*/

#define L2FETCH_CONFIG    0x0100FF00    // initial L2FETCH config [stride = 256 : width = 255 : height = 0]

/*============================================================================*/

// r0 -> const float *in_samples
// r1 -> float *delay_line
// r2 -> const float *coefs
// r3 -> uint32_t taps
// r4 -> uint32_t length
// r5 -> float_a8_t *out_samples

qhdsp_fir_af:
{
    ALLOCFRAME(#2*8)    // enough space for 4 32-bit registers
                        // Note: needs to be a multiple of 8
}
{
    memd(r29 + #0) = r17:16                    //Store r16,r17 to stack
    memd(r29 + #8) = r19:18                    //Store r18,r19 to stack
}
{
    p0 = !cmp.eq(r0, #0)                       // check NULL pointer - in_samples
    p0 = !cmp.eq(r1, #0)                       // check NULL pointer - delay_line
    p0 = !cmp.eq(r2, #0)                       // check NULL pointer - coefs
    p0 = cmp.gtu(r3, #0)                       // check taps > 0

    if (!p0.new) jump:nt .L_input_error
}
{
    r14 = lsr(r3, #6)                          // calculate lines to prefetch for coefs (length/(256/sizeof(float)))
    r7 = and(r4, #1)                           // Check if length is odd or even (0: even, 1: odd)
    p0 = cmp.gtu(r4, #0)                       // check length > 0
    p0 = !cmp.eq(r5, #0)                       // check NULL pointer - out_samples
    if (!p0.new) jump:nt .L_input_error
}
{
    r28 = r2                                   // save: r28 - coefs
    r4 = asr(r4, #1)                           // length / 2
    r10 = add(r3, r4)                          // calculate (length+taps)
    r17 = r4                                   // Store the original value of length in r17
}
{
    r12 = #1                                   // minimum lines to prefetch
    r13 = lsr(r4, #5)                          // calculate lines to prefetch for in_samples (length/(256/sizeof(float)))
    r16 = r3                                   // Store the original value of taps in r16
    r10 = add(r10, #-1)                        // calculate (length+taps-1)
}
{
    r6 = asl(r10, #2)                          // sizeof modulo buffer in bytes = taps * 4 (sizeof(float))
    cs0 = r1                                   // set base address for modulo buffer - write/read
    r18 = r0                                   // Store the original value of input buff address in r18
}
{
    r13 = max(r13, r12)                        // avoid zero lines to prefetch
    r14 = max(r14, r12)                        // avoid zero lines to prefetch
    r6.h = #0
    r19 = r1                                   // Store the original value of delay line address in r19
}
{
    r13 = add(r13, ##L2FETCH_CONFIG)           // add lines to prefetch to initial L2FETCH config
    r3 = add(r3, #-1)                          // taps - 1
    m0 = r6                                    // set modulo size - write/read
}
{
    r14 = add(r14, ##L2FETCH_CONFIG)           // add lines to prefetch to initial L2FETCH config
    l2fetch(r0, r13)
}
{
    r8 = r5                                    // r8 = out_samples
    r12 = addasl(r1, r3, #2)                   // Store &delay_line[taps-1] in r12
    l2fetch(r2, r14)
}
{
    r9 = r1                                    // Store original value of r1 (&delay_line[0]) in r9
    r11 = memw(r2++#4)                         // coefs[0]
    p1 = cmp.eq(r7, #1)                        // Set predicate if length is odd
    loop1(.L_qhdsp_fir_af_outer_loop,r4)       // Setup outer loop for (length/2) iterations
}
    .falign
.L_qhdsp_fir_af_outer_loop:
{
    r1 = r12                                   //Updating r1 to the value of r12 in each iteration
    r13 = add(r12,#4)                          // &delay_line[1]
    r6 = memw(r0++#4)                          // r6 = in_samples[i]
    memw(r12++#-4:circ(m0)) = r6.new           // store in_samples[i] to delay_line buffer
}
{
    r7 = memw(r0++#4)                          // r7 = in_samples[i+1]
    memw(r13++#-4:circ(m0)) = r7.new           // store in_samples[i+1] to delay_line buffer
}
{
    r4 = sfmpy(r6, r11)                        // Calculate in_samples[i]*coefs[0]
    r6 = memw(r12++#-4:circ(m0))               // Read next iteration delay line element for ith sample output
    loop0(.L_qhdsp_fir_af_inner_loop,r3)       // Setup inner loop for (taps-1) iterations
}
{
    r5 = sfmpy(r7, r11)                       // Calculate in_samples[i+1]*coefs[0]
    r7 = memw(r13++#-4:circ(m0))              // Read next iteration delay line element for (i+1)th sample output
    r11 = memw(r2++#4)                        // Load coefs[1]
}
    .falign
.L_qhdsp_fir_af_inner_loop:
{
    r4 +=sfmpy(r6, r11)                        // Calculate in_samples[i+j]*coefs[j]
    r5 +=sfmpy(r7, r11)                        // Calculate in_samples[i+1+j]*coefs[j]
    r6 = memw(r12++#-4:circ(m0))               // Calculate in_samples for next j iteration
    r7 = memw(r13++#-4:circ(m0))
}
{
    r11 = memw(r2++#4)                         //Load coefs[j]
}:endloop0
{
    r12 = add(r1,#8)                            // Update the delay line address by 8 bytes (2 elements) before next outer loop iter  
    memd(r8++#8) = r5:4                        // out_samples[i] = sum1; out_samples[i+1] = sum2;
    r2 = add(r28,#4)                           // Set r2 to point to 2nd coeff for next iteration
    r11 = memw(r28+#0)                         // Store coeff[0] in r11 for next iteration
}:endloop1

{
    if(!p1) jump:nt .L_update_delay            // If length is even, skip subsequent computations for last sample
    r6 = memw(r0++#4)                          // r6 = in_samples[i]. Only used if there are remaining samples
}

    .falign
.L_remaining_samples:
{
    memw(r1++#-4:circ(m0)) = r6                // store in_samples[i] to delay_line buffer
    loop1(.L_loop_taps,r3)                     // Set up inner loop over no of taps for MAC calculation
}
{
    r11 = memw(r2++#4)                         // Load coefficient for next iteration
    r6 = memw(r1++#-4:circ(m0))                // Load delay_line value for next iteration
    r4 = sfmpy(r6, r11)                        // Compute coeffs[0]*delay_line[0], for current iteration
}
    .falign
.L_loop_taps:                                  // Loop over (taps-1) times and compute MAC for current iteration and update values for next iteration (in same packet)
{
    r11 = memw(r2++#4)                         // Load coefficient for next iteration
    r6 = memw(r1++#-4:circ(m0))                // Load delay_line value for next iteration
    r4 += sfmpy(r6, r11)                       // Compute coeffs[0]*delay_line[0], for current iteration
}
{
    nop
}:endloop1
{
    memw(r8++#4) = r4                          // Store the last remaining output
}
    .falign
.L_update_delay:                               // Move (taps-1) elements from end to front. Copy 'length' samples from input to the end.
{
    r6 = addasl(r9, r17, #2)                   // &delay_line[length]
    loop0(.L_update_delay_loop_1, r3)          // Set up loop for (taps-1) iterations
}
    .falign
.L_update_delay_loop_1:                        // memmove(delay_line, &delay_line[length], (taps-1)*sizeof(float))
{
    r5 = memw(r6++#4)
    memw(r9++#4) = r5.new
}
{
    nop
}:endloop0

    .falign
.L_fir_exit:
{
    r0 = #0
    r17:16 = memd(r29 + #0)
    r19:18 = memd(r29 + #8)
}
{
    DEALLOC_RETURN
}
    .falign
.L_input_error:                                // frame was allocated on entry, so must be released here
{
    r0 = #-1
    DEALLOC_RETURN
}

    .size    qhdsp_fir_af, .-qhdsp_fir_af
