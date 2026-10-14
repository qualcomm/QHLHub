/* ================================================================================ *
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear

     ALGORITHM
       BLock fir - real coeficients and data.

     OPTIMIZATIONS
       Unroll filter loop by 2 and filter 4 streams at once, so unroll outer loop by 4.

     RESTRICTIONS
       Taps must be multiple of 2. If odd taps needed pad with 0.
       Ptrs to data (input and output) and coefficients must be aligned to 8bytes.
       Note: Coeffs are read from the end in this optimised implementation.
 */
#if 0
void bkfir_ci(float *in, float *coefs, float * out, int ntaps, int nsamps)
{
    int i, j;
    float sum0,sum1,sum2,sum3,sum4,sum5,sum6,sum7;

    for (i=0; i<nsamps; i+=4)
    {
        sum0 = in[i  ] * coefs[0];
        sum1 = in[i+1] * coefs[0];
        sum2 = in[i+2] * coefs[0];
        sum3 = in[i+3] * coefs[0];

        sum4 = in[i+1] * coefs[1];
        sum5 = in[i+2] * coefs[1];
        sum6 = in[i+3] * coefs[1];
        sum7 = in[i+4] * coefs[1];
        for (j=2; j<ntaps; j+=2)
        {
            sum0 += in[i+j  ] * coefs[j];
            sum1 += in[i+j+1] * coefs[j];
            sum2 += in[i+j+2] * coefs[j];
            sum3 += in[i+j+3] * coefs[j];

            sum4 += in[i+j+1] * coefs[j+1];
            sum5 += in[i+j+2] * coefs[j+1];
            sum6 += in[i+j+3] * coefs[j+1];
            sum7 += in[i+j+4] * coefs[j+1];
        }
        //spliting odd and even also helps accuracy
        out[i+0] = sum0 + sum4;
        out[i+1] = sum1 + sum5;
        out[i+2] = sum2 + sum6;
        out[i+3] = sum3 + sum7;
    }
}
#endif
/*
     PERFORMANCE
        packets = n*m/2 + 3*n/4 + 10 

     CODESIZE
        320bytes
 */
/* ================================================================================ */
          .text
          .p2align 2
          .p2align 4,,15
          .globl  qhdsp_fir_af_asm_opt
          .type qhdsp_fir_af_asm_opt, @function
/*============================================================================*/

#define L2FETCH_CONFIG    0x0100FF00    // initial L2FETCH config [stride = 256 : width = 255 : height = 0]

/*============================================================================*/
qhdsp_fir_af_asm_opt:
/* ================================================================================ */
//scaler calling registers
#define   x_in     r0       //real data in
#define   coefs_in r1       //coefficients pre-expended by 32x
#define   y_out    r2       //filtered output
#define   mtaps    r3       //number of taps
#define   nsamps   r4       //number of outputs
//scaler registers
#define   coefs    r7       //temp coef ptr
#define   xptr     r6       //temp pointer for inner loop
#define   c0       r5       //even coefficients
#define   c1       r4       //odd coefficients
#define   c1_      r27      //copy forwards of odd coefs.
#define   c0c1     r5:4     //pairs of coefs loaded
#define   s1s0     r9:8     //accumulators 0, 1
#define   s1       r9       //odd sample accumulator
#define     s0     r8       //
#define   s3s2     r11:10   //accumulators 2, 3
#define   s3       r11      //odd sample accumulator
#define     s2     r10      //even sample accumulator
#define   s5s4     r13:12   //accumulators 4, 5
#define   s5       r13      //odd sample accumulator
#define     s4     r12      //even sample accumulator
#define   s7s6     r15:14   //accumulators 6, 7
#define   s7       r15      //odd sample accumulator
#define     s6     r14      //even sample accumulator
#define   x1x0     r17:16   //
#define   x1       r17      //samples 4i+1
#define     x0     r16      //samples 4i+0
#define   x3x2     r19:18   //
#define   x3       r19      //samples 4i+3
#define     x2     r18      //samples 4i+2
#define   x5x4     r21:20   //
#define   x5       r21      //samples 4i+5
#define     x4     r20      //samples 4i+4
/* ================================================================================ */
          {
               allocframe(#48)                            //allocate 48 bytes on stack
          }
          {
               p0 = !cmp.eq(r0, #0)                       // check NULL pointer - in_buffer
               p0 = !cmp.eq(r1, #0)                       // check NULL pointer - coeffs
               p0 = !cmp.eq(r2, #0)                       // check NULL pointer - out_buffer
               p0 = cmp.gtu(r3, #0)                       // check no of taps > 0

               if (!p0.new) jump:nt .L_input_error
          }
          {
               p0 = cmp.gtu(r4, #0)                       // check no of samples > 0
               if (!p0.new) jump:nt .L_input_error
          }
          {
               r12 = #1
               r13 = lsr(r4, #6)                          // calculate lines to prefetch for in_samples (length/(256/sizeof(float)))
               r14 = lsr(r3, #6)                          // calculate lines to prefetch for coefs (length/(256/sizeof(float)))
          } {
               memd(sp+#32) = r23:22                      // Save r22,r23 to stack
               memd(sp+#40) = r25:24                      // Save r24,r25 to stack
               r13 = max(r13, r12)                        // avoid zero lines to prefetch
               r14 = max(r14, r12)                        // avoid zero lines to prefetch
          } {
               r13 = add(r13, ##L2FETCH_CONFIG)           // add lines to prefetch to initial L2FETCH config
               r14 = add(r14, ##L2FETCH_CONFIG)           // add lines to prefetch to initial L2FETCH config
          } {
               r22 = and(nsamps, #3)                      // No of leftover samples (if nsamps is not a multiple of 4)
               r24 = mtaps                                // Store the value of mtaps in r24
               mtaps = lsr(mtaps, #1)                     // untroll inner loop by 2
               l2fetch(x_in, r13)
          } {
               memd(sp+#24) = r27:26                      //save r26,r27 to stack
               p1 = cmp.gtu(r22, #0)                      // Check if nsamps if a multiple of 4 or not. If yes, p1=0
               r26 = nsamps                               //Store the original value of nsamps in r26
               coefs_in = addasl(coefs_in, mtaps, #3)     // Store &input[mtaps-1] to coefs_in
          } {
               memd(sp+#8) = r19:18                       //save r18,r19 to stack
               memd(sp+#16) = r21:20                      //save r20,r21 to stack
               mtaps = add(mtaps, #-1)                    //correct for inner loop pipeline
               nsamps = lsr(nsamps, #2)                   //unroll outer loop by 4
          } {
               memd(sp+#0) = r17:16                       //save r16,r17 to stack
               loop1(.L_loopi, nsamps)                    //setup outer filter loop
               p0 = !cmp.eq(r0,r0)                        //disable p0 predicate
               nop
          } {
               l2fetch(coefs_in, r14)
               r25 = x_in                                 //Store the value of &input[0] in r25 for use at the end
          }
/* ================================================================================ */
.L_loopi:
          {    s0 = sfadd(s0, s4)                         //[P, 0]sum up accumulators 0,4 from last outputs
               s1 = sfadd(s1, s5)                         //[P, 0]sum up accumulators 1,5 from last outputs
               x1x0 = memd(x_in++#0<<3)                   //load first 2 samples for this iteration
               xptr = add(x_in, #8)                       // Increment ptr to input by 2 samples
          } {
               s6 = sfadd(s2, s6)                         //[P, 1]sum up accumulators 2,6 from last outputs
               s7 = sfadd(s3, s7)                         //[P, 1]sum up accumulators 3,7 from last outputs
               c0c1=memd(coefs_in+#-8)                    //[0, 0]load last 2 coefs
               nop
          } {
               x3x2 = memd(xptr++#1<<3)                   //load 2nd pair of samples
               loop0(.L_loopj, mtaps)                     //set up inner loop count
               x_in = add(x_in, #16)                      //update input ptr by 4 samples
               coefs= add(coefs_in,#-16)                  //decrement coefs by 4 samples
          } {
         if(p0)memd(y_out++#1<<3)= s1s0                   //[P, 3]save first 2 outputs from previous iteration 
               s0 = sfmpy(x0, c0)                         //[0, 2]initial x[4i  ]* c[2j+0]
               s1 = sfmpy(x1, c0)                         //[0, 2]initial x[4i+1]* c[2j+0]
               c1_ = c1
          } {
               s2 = sfmpy(x2, c0)                         //[0, 3]initial x[4i+2]* c[2j+0]
               s3 = sfmpy(x3, c0)                         //[0, 3]initial x[4i+3]* c[2j+0]
               x5x4 = memd(xptr++#1<<3)                   //[0, 3]load samples 4,5
          } {
               s4 = sfmpy(x1, c1_)                        //[0, 4]initial x[4i+1]* c[2j+1]
               s5 = sfmpy(x2, c1_)                        //[0, 4]initial x[4i+2]* c[2j+1]
               x1x0 = combine(x3, x2)                     //[0, 4]update delay line of samples
               c0c1=memd(coefs_in+#-16)                   //[1, 0]load next previous pair of coefs
          } {
         if(p0)memd(y_out++#1<<3)= s7s6                   //[E, 2]store y[4*i+2] y[4*i+3]
               s6 = sfmpy(x3, c1_)                        //[0, 5]initial x[4i+3]* c[2j+1]
               s7 = sfmpy(x4, c1_)                        //[0, 5]initial x[4i+4]* c[2j+1]
               x3x2 = combine(x5, x4)                     //[0, 5]update delay line of samples
          }
/* ================================================================================ */
        .balign 64
.L_loopj:
          {    s0 += sfmpy(x0, c0)                        //[1, 2]accumulate x[4i  ]* c[2j+0]
               s1 += sfmpy(x1, c0)                        //[1, 2]accumulate x[4i+1]* c[2j+0]
               c1_ = c1                                   //[1, 2]copy forward c1
               x5x4 = memd(xptr++#1<<3)                   //[1, 2]load next 2 samples
          } {
               s2 += sfmpy(x2, c0)                        //[1, 3]accumulate x[4i+2]* c[2j+0]
               s3 += sfmpy(x3, c0)                        //[1, 3]accumulate x[4i+3]* c[2j+0]
               p0 = cmp.eq(r0, r0)                        //[1, 3]enable store predicate
               #dcfetch(coefs)
          } {
               s4 += sfmpy(x1, c1_)                       //[1, 4]accumulate x[4i+1]* c[2j+1]
               s5 += sfmpy(x2, c1_)                       //[1, 4]accumulate x[4i+2]* c[2j+1]
               x1x0 = combine(x3, x2)                     //[1, 4]update delay line of samples
               c0c1= memd(coefs+#-1<<3)                   //[2, 0]load new pair of coefs
          } {
               s6 += sfmpy(x3, c1_)                       //[1, 5]accumulate x[4i+3]* c[2j+1]
               s7 += sfmpy(x4, c1_)                       //[1, 5]accumulate x[4i+4]* c[2j+1]
               x3x2 = combine(x5, x4)                     //[1, 5]update delay line of samples
               coefs = add(coefs, #-8)                    //decrement ptr to coeffs by 2 samples
          }:endloop0:endloop1
/* ================================================================================ */
          {    s0 = sfadd(s0, s4)                         //[E, 0]sum up accumulators 0,4 for last outputs
               s1 = sfadd(s1, s5)                         //[E, 0]sum up accumulators 1,5 for last outputs
               nop
          } {
               s2 = sfadd(s2, s6)                         //[E, 1]sum up accumulators 2,6 for last outputs
               s3 = sfadd(s3, s7)                         //[E, 1]sum up accumulators 3,7 for last outputs
               memd(y_out+#0<<3) = s1s0                   //[E, 2]save penultimate output pair
               nop
          } {
               memd(y_out+#1<<3) = s3s2                   //[E, 2]save final output pair
               r27 = add(r24, #-1)                        //Store the value of (mtaps-1) in r28
               if(!p1) jump:nt .L_update_delay            //Skip computation ofr left out samples if nsamps is a multiple of 4
          }

.left_out_samples:
{
     loop1(.L_loopx, r22)
     r24 = add(r24, #-2)                                  // performing one mac before inner most loop and other mac after inner most loop
     y_out = add(y_out, #16)
     xptr = x_in
}
.L_loopx:
{
     r23 = xptr                                           // &in[i]
     coefs = add(coefs_in, #-4)                           // &coefs[0]
     s0 = #0
}
{
     x0 = memw(xptr++#1<<2)                               // x0 = in[i]
     c0 = memw(coefs++#-4)                                // c0 = coefs[0]
     loop0(.L_loopy, r24)
}
{
     s0 = sfmpy(x0, c0)                                   //  sum0 = in[i  ] * coefs[0];
     x0 = memw(xptr++#1<<2)                               //  in[i+j] j = 1.
     c0 = memw(coefs++#-4)                                // coefs[j], j = 1.
}

.L_loopy:
{
     s0 += sfmpy(x0, c0)                                  // sum0 += in[i+j  ] * coefs[j];
     x0 = memw(xptr++#1<<2)
     c0 = memw(coefs++#-4)
}:endloop0
{
     s0 += sfmpy(x0, c0)
     memw(y_out++#1<<2) = s0.new
     xptr = add(r23, #4)
}:endloop1
 
/* =======Updation of input buffer for next  API call (correct ordering of history in buffer)=========*/
//memmove(&input_buff_f_ASM_ptr[0], &input_buff_f_ASM_ptr[block_size], (tap_length-1) * sizeof(float));
//r25 -> &input_buff_f_ASM_ptr[0]
//r26 -> block_size
//r27 -> taps - 1
//r16 -> &input_buff_f_ASM_ptr[block_size]
//r15 -> To load and store values

.L_update_delay:                                          // Move last (taps-1) elements from
{
    r16 = addasl(r25, r26, #2)                            // &input_buff_f_ASM_ptr[block_size]
    loop0(.L_update_delay_loop_1, r27)                    // Set up loop for (taps-1) iterations
}
    .falign
.L_update_delay_loop_1:                                   // memmove(delay_line, &delay_line[length], (taps-1)*sizeof(float))
{
    r15 = memw(r16++#4)
    memw(r25++#4) = r15.new
}:endloop0

.deallocation:                                            // Restore the registers loaded onto stack
{
     r0 = #0
     r17:16 = memd(sp+#0)
     r19:18 = memd(sp+#8)
}
{
    r21:20 = memd(sp+#16)
    r27:26 = memd(sp+#24)
}
{
    r23:22 = memd(sp+#32)
    r25:24 = memd(sp+#40)
}
{
     dealloc_return                                       //return to caller
}
    .falign
.L_input_error:
{
    r0 = #-1
    jumpr r31
}
/* ================================================================================ */
       .size  qhdsp_fir_af_asm_opt, .-qhdsp_fir_af_asm_opt
/* ================================================================================ */
