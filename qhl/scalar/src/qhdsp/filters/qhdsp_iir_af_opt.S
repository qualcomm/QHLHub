/***************************************************************************
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
****************************************************************************/
/*
 *-----------------------------------------------*
 * Implement a cascade of biquads, i.e.,         *
 * transfer function of:                         *
 *             1 + c1*z^-1 + c2*z^-2             *
 *     H(z) = -----------------------            *
 *             1 + c3*z^-1 + c4*z^-2             *

    void iir2_cn(float * input, float *output, float * coefs, float *history, int samples)
    {
            int i;
            float out, in ; 
            float a0,a1,b0,b1,b2;
            b1 = coefs[1];
            b2 = coefs[2];
            a1 = coefs[3];
            a2 = coefs[4];
            for(i=0; i < samples; i++) {
                       Direct Form I
                       in = input[i];
                       out = in + b1*history[0] + b2*history[1] 
                            - a1*history[OUTPUT+0] - a2*history[OUTPUT+1];

                       Update history.
                       history[INPUT+1]= history[INPUT+0];
                       history[INPUT+0]= in;
                       history[OUTPUT+1] = history[OUTPUT+0];
                       history[OUTPUT+0] = out;
                       output[i] = out;
            }
    }

    CODESIZE 
         320 bytes STACK 24 bytes
    PERFORMANCE
         samples*2 + 9  inlcusding cal overhead

    OPTIMIZATION
        unrolled loop 4 times shared delay lines 
        assume b0 = 1.f so 1 less mpy
        sequence of biquads has 1 gain stage added.
*/
/*[=============================================================================]*/
    .file   "qhdsp_iir_af_opt.S"
    .text
    .p2align 2
    .p2align 4,,15
    .globl qhdsp_iir_af_opt
    .type    qhdsp_iir_af_opt, @function
/*[=============================================================================]*/
#define  xin       r0     //input ptr
#define  yout      r1     //output ptr
#define  coef      r2     //ptr to coefs b0-b2,a0-a1
#define  state     r3     //ptr to previous inputs and outputs
#define  samples   r4     //number of outputs
#define  x0        r4     //input value 4*i+0
#define  x1        r5     //input value 4*i+1
#define  x1_x0     r5:4   //
#define  x2        r6     //input value 4*i+2
#define  x3        r7     //input value 4*i+3
#define  x3_x2     r7:6   //
#define  y0        r8     //output value 4*i+0
#define  y1        r9     //output value 4*i+1
#define  y1_y0     r9:8   //
#define  y2        r10    //output value 4*i+2
#define  y3        r11    //output value 4*i+3
#define  y3_y2     r11:10 //
#define  x_2       r16    //in history i-2
#define  x_1       r17    //in history i-1
#define  x_1_x_2   r17:16 //
#define  y_2       r18    //output history i-2
#define  y_1       r19    //output history i-1
#define  y_1_y_2   r19:18 //
#define  a2_a1     r13:12 //coefs a2,a1 recursive coefs 
#define  a1        r12    //coefs a1
#define  a2        r13    //coefs a2
#define  b0        r28    //coefs b0
#define  b2_b1     r15:14 //coefs b2,b1 forward coefs  b0 assumed 1,f
#define  b1        r14    //coefs b1
#define  b2        r15    //coefs b2
#define leftover   r20
/*[=============================================================================]*/
qhdsp_iir_af_opt:
/*[=============================================================================]*/
   	  {
		  p0 = !cmp.eq(r0, #0)                       // check NULL pointer - in_samples
		  p0 = !cmp.eq(r1, #0)                       // check NULL pointer - coefs
		  p0 = !cmp.eq(r2, #0)                       // check NULL pointer - states
		  p0 = cmp.gtu(r3, #0)                       // check num_biquads > 0
		  if (!p0.new) jump:nt .L_input_error
	  } {
		  p0 = cmp.gtu(r4, #0)                       // check length > 0
		  p0 = !cmp.eq(r5, #0)                       // check NULL pointer - out_samples
		  if (!p0.new) jump:nt .L_input_error
	  } {   
	      allocframe(#24)                //alloc stack
      } {
          memd(sp+#0) = r17:16           //save regs 16,17
		  memd(sp+#8) = r19:18           //save regs 18,19
	  } {
		  memd(sp+#16) = r21:20			 //save regs 20,21
	  } {
		  b0 = memw(coef+#0)			 //load coefficient b1
	      p0 = cmp.eq(samples,#1)		 //Exit if no of samples = 1,2
		  p0 = cmp.eq(samples,#2)
		  if(p0.new) jump:nt .L_iir_type1_done
	  } {		  
		  a1 = memw(coef+#8)			 //load coefficient a1 
		  samples = lsr(samples, #2)     //do 4 outputs per loop
		  p0 = cmp.eq(samples,#3)		 //Check if no of samples = 3 
		  leftover = and(samples, #3)
      } {
		  b1 = memw(coef+#4)			 //load coefficient b2
		  b2 = memw(coef+#12)			 //load coefficient a2		  
	  } {
		  if(p0) jump:nt .L_remaining_samples 		//Process outside the loop if no of samples = 3
          a2 = memw(coef+#16)			 			//load coefficient b0
		  loop0(.L_sample,samples)
      } 
      .balign 64
.L_sample: 
	  { 
		  y1_y0  = memd(xin++#1<<3)      //[0, 0]first 2 inputs
          x_1_x_2 = memd(state+#0<<3)    //history of forward values
      } {
		  x1_x0 = combine(y1,y0)         //[0, 1]copy inputs for later use
          y0 = sfmpy(y0, b0)			 //b0*x0
		  y1 = sfmpy(y1, b0)			 //b0*x1          
      } {
          y0 += sfmpy(b1, x_1)           //[0, 1]update output 4i+0
          y1 += sfmpy(b1,x0)             //[0, 2]update output 4i+1
          y_1_y_2 = memd(state+#1<<3)    //[P   ]read output history
      } {
          y0 += sfmpy(b2,x_2)            //[0, 2]update output 4i+0
          y1 += sfmpy(b2,x_1)            //[0, 3]update output 4i+1
      } {
		  y3_y2  = memd(xin++#1<<3)      //[0, 3]read inputs 2,3
          y0 -= sfmpy(a1,y_1)            //[0, 4]update output 4i+0
	  } {
          y0 -= sfmpy(a2,y_2)            //[0, 3]update output 4i+0
          y1 -= sfmpy(a2,y_1)            //[0, 4]update output 4i+1
      } {
          x3_x2 = combine(y3, y2)        //[0, 5]save inputs 2,3
          y2 = sfmpy(y2, b0)
		  y3 = sfmpy(y3, b0)
      } {
          y1 -= sfmpy(a1,y0)             //[0, 5]update output 4i+1
          y2 += sfmpy(b1,x1)             //[0, 5]update output 4i+2
      } {
          memd(yout++#1<<3) = y1_y0      //[0, 6]save outputs 0,1
          y2 += sfmpy(b2,x0)             //[0, 6]update output 4i+2
          y3 += sfmpy(b1,x2)             //[0, 6]update output 4i+3
      } {
          y2 -= sfmpy(a2,y0)             //[0, 7]update output 4i+2
          y3 += sfmpy(b2,x1)             //[0, 7]update output 4i+3
          x_1_x_2 = combine(x3,x2)       //[0, 7]update input delay line
      } {
		  y2 -= sfmpy(a1,y1)             //[1, 8]update output 4i+2
          y3 -= sfmpy(a2,y1)             //[1, 8]update output 4i+3
          memd(state+#0<<3) = x_1_x_2    //save previous inputs
      } {
          y3 -= sfmpy(a1,y2)             //[1, 9]update output 4i+3
      } {
          memd(state+#1<<3) = y3_y2     //y_1_y_2    //save previous outputs
          memd(yout++#1<<3) = y3_y2      //[1,10]
      }:endloop0 
	  {
		  p0 = cmp.eq(leftover,#0)
		  if(p0.new) jump:nt .L_iir_type1_done
	  }	  
	  .balign 64
.L_remaining_samples:
	  {
		  loop0(.L_loop_remaining_samples, leftover)
	  }
.L_loop_remaining_samples:
	  { 
		  y0  = memw(xin++#1<<2)      //[0, 0]fuirst 2 inputs
          x_1_x_2 = memd(state+#0<<3)    //history of forward values
      } {
		  x0 = y0				         //[0, 1]copy inputs for later use
          y0 = sfmpy(y0, b0)			 //b0*x0
      } {
          y0 += sfmpy(b1, x_1)           //[0, 1]update output 4i+0
          y_1_y_2 = memd(state+#1<<3)    //[P   ]read output history
      } {
          y0 += sfmpy(b2,x_2)            //[0, 2]update output 4i+0
      } {
          y0 -= sfmpy(a1,y_1)            //[0, 4]update output 4i+0
	  } {
          y0 -= sfmpy(a2,y_2)            //[0, 3]update output 4i+0
      } {
          memw(yout++#1<<2) = y0	      //[0, 6]save outputs 0,1
      } {
          x_1_x_2 = combine(x0,x_1)       //[0, 7]update input delay line
		  y_1_y_2 = combine(y0,y_1)
      } {
          memd(state+#0<<3) = x_1_x_2    //save previous inputs
          memd(state+#1<<3) = y_1_y_2     //y_1_y_2    //save previous outputs
      }:endloop0
	  .balign 64
.L_iir_type1_done:	  
	  {
	      r17:16 = memd(sp+#0)
          r19:18 = memd(sp+#8)           //retrieve regs
      }
	  {
		  r21:20 = memd(sp+#16)
	  }
	  {
		  dealloc_return                 //restore stack and return
	  }
	  .balign 64
.L_input_error:
{
    r0 = #-1
    jumpr r31
}	  
/*[=============================================================================]*/
    .size    qhdsp_iir_af_opt, .-qhdsp_iir_af_opt
/*[=============================================================================]*/
