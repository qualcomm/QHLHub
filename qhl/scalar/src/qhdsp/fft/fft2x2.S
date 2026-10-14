/** ====================================================================
* Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
* SPDX-License-Identifier: BSD-3-Clause-Clear

/* ==================================================================== */
/*                                                                      */
/*                       QUALCOMM  QDSP HEXAGON                         */
/*                                                                      */
/*                       Copyright (c) 2022                             */
/*                       All Rights Reserved                            */
/*                                                                      */
/* ==================================================================== */
      .file "fft2x2.S"
/*   Description                                                        */
/*   ===========                                                        */
/*   Perform complex fft on input data x and place in output array y    */
/*   Uses a mix radix method to deal with 2^i with radix2^2  used to    */
/*   perform most of the FFT.                                           */
/*   THe fft is implemented as a decimation in time algorithm, the first*/
/*   stage is either radix2 or radix4 depending on n.                   */
/*   The mian fft body performs a radix2 squared implementation this is */
/*   done to save registers and latency enabling 2 threads to run 100%  */
/*   performance on a 3 thread core. This also saves twiddle factor     */
/*   memory.                                                            */
/*                                                                      */
/*   Function Primitive                                                 */
/*   ==================                                                 */
/*                                                                      */
/*         fft2x2_asm(float * x, float * y, float * w, int n);          */
/*                                                                      */
/*    o Input, Output & twiddles are real imaginary parts interleaved   */
/*      Real is in Even positions                                       */
/*      Data and Twiddles assumed aligned to 8byte boundaries only.     */
/*                                                                      */
/*   Implementation                                                     */
/*   ==============                                                     */
/*    o Main loop is a Radix2x2 DIT transform                           */
/*    o A pre-condition loop performs initial bit reversal of data and  */
/*      first radix2 or radix4 butterfly.                               */
/*    o Special twiddle factor table has been pre interleaved to reduce */
/*      address complexity, twiddles are in order.                      */
/*                                                                      */
/*      2 layers of 2 radix2 are created only W and W^2 needed, W^3 is  */
/*      generated at run time, so the radix4 effect is slightly less    */
/*      accurate than a true radix4 as W*W2 is effectively done off line*/
/*      in double precision, but fma unit used to reduce ops and latency*/
/*                                                                      */
/*               Y0 = X0 + W1.X1                                        */
/*               Y1 = X0 – W1.W1                                        */
/*               Y2 = X2 + W1.X3                                        */
/*               Y3 = X2 – W1.W3                                        */
/*                                                                      */
/*               Z0 = X2 + W2.Y2                                        */
/*               Z1 = X1 –jW2.Y2                                        */
/*               Z2 = X2 - W2.Y3                                        */
/*               Z3 = X1 +jW2.Y3                                        */
/*       By using this architecture we are also able to use the         */
/*       optimization:                                                  */
/*                                                                      */
/*               Y0r = X0r + (Wr.X1r - Wi.X1i)                          */
/*               Y0i = X0i + (Wi.X1r + Wr.X1i)                          */
/*               Y1r = X0r - (Wr.X1r - Wi.X1i)                          */
/*               Y1i = X0i - (Wi.X1r + Wr.X1i)                          */
/*       This would normally take 8 float ops. Taking the real part as  */
/*       an example.                                                    */
/*                                                                      */
/*               Y1r = 2*X0r - implemeted by adding 1 to exponent       */
/*               X0r +=  Wr.X1r                                         */
/*               X0r -=  Wi.X1i                                         */
/*               Y1r = Y1r - X0r                                        */
/*       This is now only 3/4 of the float ops. The only change is that */
/*       a true 0 will become 2^-127, which is close to zero in reality */
/*       and will not affect results.                                   */
/*       Signal should be magnitude less than 2^127, which is also      */
/*       reasonable. A true radix4 implementation is 14 packets but will*/
/*       not register allocate with the 2 thread constraint, this new   */
/*       architecture is 12 packets and fits resources. (16% speedup)   */
/* ==================================================================== */
/*                                                                      */
/*   Performance Summary                                                */
/*   ===================     Cycles Count                               */
/*   N = 2* 4^(K)           (3*N+7)*(K) + 5N/4 + 17                     */
/*   N = 4^K                (3*N+7)*(K-1) + 9N/4 + 14                   */
/*                                                                      */
/*   N = 512 K = 4                                                      */
/*   N = 256 K = 4           2932                                       */
/*   N = 128 K = 3                                                      */
/*                                                                      */
/*   Codesize                                                           */
/*   ==========                                                         */
/*   Text                    1080 bytes                                 */
/*   Stack                   80  bytes                                  */
/*   Twiddle Factors         2048 bytes  --for max 512pt fft            */
/* ==================================================================== */ 
/*   History                                                            */
/*   =======                                                            */
/*   Author                  Date         Comments                      */
/*   ----------------------------------------------------------------   */
/*   David J. Hoyle         12.29.2022    radix2 squared creation.      */
/*   David J. Hoyle         01.12.2023    rescheduled reduce stalls     */
/* ==================================================================== */
               .text
               .p2align 2
               .p2align 4,,15
               .global fft2x2_asm
               .type   fft2x2_asm, @function
/* ==================================================================== */
#define   ptr_x    r0     //base pntr to complex float input time domain
#define   ptr_y    r1     //base pntr to complex float output frequency 
#define   ptr_w    r2     //base pntr to precomuted twiddle factor tables
#define   n        r3     //size of fft, 2^log2(n)
/* ==================================================================== */
#define   logn     r8     //log2n fft size, determine r2 or r4 front end
#define   logn_    r16    //copy of logn
#define   n_       r17    //copy of n
#define   n_4      r14    //n/4
#define   fmpy2    r28    //special coeff. to get 2.0*x in float using int
#define   nw       r0     //size of jump between twiddle factors
#define   nk       r1     //distanle between legs of r4 butterfly
#define   x0ix0r   r11:10 //to leg 0
#define   x0r      r10    //data to leg 0
#define   x0i      r11    //data to leg 0
#define   y0iy0r   r9:8   //input data to leg 0
#define   y0r      r8     //x0r
#define   y0i      r9     //x0i
#define   x1ix1r   r21:20 //data to leg 1
#define   x1r      r20    //input data to leg 1
#define   x1i      r21    //input data to leg 1
#define   x2ix2r   r7:6   //data to leg 2
#define   x2r      r6     //input data to leg 2
#define   x2i      r7     //input data to leg 2
#define   x3ix3r   r1:0   //data to leg 3
#define   x3r      r0     //input data to leg 3
#define   x3i      r1     //input data to leg 3
#define   y1r      r2     //output stage0 leg 1
#define   y1i      r3     //output stage0 leg 1
#define   y3r      r4     //output leg 3 of r4 butterfly
#define   y3i      r5     //output leg 3 of r4 butterfly
#define   z1iz1r   r13:12 //leg 1 of r4 2nd stage butterfly
#define   z1r      r12    //leg 1 of r4 2nd stage butterfly
#define   z1i      r13    //leg 1 of r4 2nd stage butterfly
#define   z2iz2r   r15:14 //output leg 2 of r4 butterfly
#define   z2r      r14    //real leg 2 of r4 2nd stage butterfly
#define   z2i      r15    //imag leg 2 of r4 2nd stage butterfly
#define   z3iz3r   r17:16 //output leg 3 of r4 2nd stage butterfly
#define   z3r      r16    //real leg 3 of r4 2nd stage butterfly
#define   z3i      r17    //imag leg 3 of r4 2nd stage butterfly
#define   Mnk      M0     //address reg containin nk
#define   Mnw      M1     //address reg containin nw
#define   nk3      r27    //2x distance between legs of r4 butterfly
#define   wtop     r26    //upper limit of twiddle table
#define   wi       r22    //pointer to twiddle factor table
#define   yi       r23    //pointer to input of r4 butterfly
#define   yo       r24    //pointer output r4 butterfly
#define   yo_      r25    //copy of pointer to r4 butterfly
#define   yo__yo   r25:24 //packed copies of yo and yo_ 
#define   w2iw2r   r21:20 //w^2 twiddle factor
#define   w2r      r20    //real w^2 twiddle factor
#define   w2i      r21    //imag w^2 twiddle factor
#define   w1iw1r   r19:18 //w twiddle factor
#define   w1r      r18    //real w twiddle factor
#define   w1i      r19    //imag w twiddle facto
/* ================================================================== */
#define   alogn    r19    //increment for bit reverse counter
#define   k        r18    //bit reverse counter
#define   r        r20    //index into input data
#define   ptr_x1   r5     //ptr to 2nd input of 1st stage of fft
#define   ptr_x2   r10    //ptr to 3nd input of 1st stage of fft
#define   ptr_x3   r11    //ptr to 4td input of 1st stage of fft
#define   ptr_y1   r21    //pointer to output leg 2 of r4 butterfly
#define   u0iu0r   r17:16 //input data to 1st stage brev(i)th
#define   u0r      r16    //real
#define   u0i      r17    //imag
#define   u1iu1r   r13:12 //input data to 1st stage brev(i+n/2 or n/4)
#define   u1r      r12    //real
#define   u1i      r13    //imag
#define   u2iu2r   r3:2   //input data to 1st stage brev(i+1 or n/2)
#define   u2r      r2     //real
#define   u2i      r3     //imag
#define   u3iu3r   r7:6   //input data to 1st stage brev(i+n/2+1 or 3n/4)
#define   u3r      r6     //real 
#define   u3i      r7     //imag
#define   v0r      r4     //real output of 1st bfly of of stage
#define   v0i      r9     //imag output of 1st bfly of of stage
#define   v1r      r28    //real output of 1st bfly of of stage
#define   v1i      r8     //imag output of 1st bfly of of stage
#define   v2r      r22    //real output of 1st bfly of of stage
#define   v2i      r23    //imag output of 1st bfly of of stage
#define   v3r      r24    //real output of 1st bfly of of stage
#define   v3i      r25    //imag output of 1st bfly of of stage
#define   o0io0r   r15:14 //output of i position
#define   o0r      r14    //real
#define   o0i      r15    //imag
#define   o1io1r   r27:26 //output of i+1,i+n/4 position
#define   o1r      r26    //real
#define   o1i      r27    //imag
#define   o2io2r   r23:22 //output of i+n/2 position
#define   o2r      r22    //real
#define   o2i      r23    //imag
#define   o3io3r   r25:24 //output of i+n/2+1, i+n/2+1 position
#define   o3r      r24    //real
#define   o3i      r25    //imag
/* ==================================================================== */
fft2x2_asm:
      {  logn = cl0(n)                //compute log2(n)
         allocframe(#96)              //allocate stage and store frame cnt.
		 nop
      } 
	  {
         memd(sp+#0) = r17:16         //save r16 & r17
         memd(sp+#8) = r19:18         //save r18 & r19
		 p1 = cmp.eq(n,#4)            //Is N = 4?
         nop
      } {
         memd(sp+#16) = r21:20        //save r20 and r21
         memd(sp+#24) = r23:22        //save r22 and r23
         nop
      } {
         memd(sp+#32) = r25:24        //save r24 and r25
         memd(sp+#40) = r27:26        //save r26 and r27
	     if(p1) jump .L_4_point  	  //if (N==4) compute 4-point fft
         nop
      } {
         p0 = tstbit(logn, #0)        //determine if pure radix4 or mixed
         n_4 = lsr(n, #2)             //n/4
         memw(sp+#48) = logn          //spill log(n)
         memw(sp+#56) = n             //spill n
      }  {
         memw(sp+#52) = ptr_y         //spill ptr_y
         memw(sp+#60) = ptr_w         //spill ptr_w
         if(!p0) jump .L_r2           //do radix2 1st stage
         if(!p0) n_4 = add(n_4, #-1)  //correct for pipeline
      }
/* ==================================================================== */
      {  r = #0                       //clear bit reverse counter
         ptr_x2 = addasl(ptr_x, n,#1) //second leg of butterfly
         alogn = lsl(#8, logn)        //setup bit reverse increment
         nop
      } {
         p3 = sp1loop0(.L_fft4, n_4)  //set up loop0 run n/4 times
         ptr_x3 = addasl(ptr_x2,n,#2) //setup 3rd leg of butterfly input
         u0iu0r=memd(ptr_x+#0<<3)     //[0,0] load leg 0 of r4 bfly
         u1iu1r=memd(ptr_x+n<<#2)     //[0,1] load leg 1 of r4 bfly
      } {
         k = alogn                    //initially bit reverse count input
         u2iu2r=memd(ptr_x2+#0<<3)    //[0,2]load leg 2 of r4 bfly
         ptr_x1 = addasl(ptr_x, n,#2) //setup leg 1 od bfly input
         ptr_y1= ptr_y                //setup output pointer
      }
/* ==================================================================== */
      .balign 64
.L_fft4:
      {  v0r = sfadd(u0r, u1r)        //[0,3] x0r + x1r - 1st stages of r4 bfly
         v0i = sfadd(u0i, u1i)        //[0,3] x0i + x1i
         u3iu3r=memd(ptr_x3+r<<#3)    //[0,3]load leg 3 of r4 bfly
      } {
         v1r = sfsub(u0r, u1r)        //[0,4]x0r - x1r
         v1i = sfsub(u0i, u1i)        //[0,4]x0i - x1i
      if(p3)memd(ptr_y++#1<<3)=o0io0r //[0,4]store leg 0 of r4 bfly
      } {
      if(p3)memd(ptr_y++#1<<3)=o1io1r //[0,5]store leg 1 of r4 bfly
         r = brev(k)                  //[0,5]create bit reversed index
      } {
      if(p3)memd(ptr_y++#1<<3)=o2io2r //[0,6]store leg 2 of r4 bfly
         v2r = sfadd(u2r, u3r)        //[0,6]x2r + x3r
         v2i = sfadd(u2i, u3i)        //[0,6]x2i + x3i
      } {
      if(p3)memd(ptr_y++#1<<3)=o3io3r //[0,7] store leg 3 of r4 bfly
         v3r = sfsub(u2r, u3r)        //[0,7]x2r - x3r
         v3i = sfsub(u2i, u3i)        //[0,7]x2i - x3i
      } {
         o0r = sfadd(v0r, v2r)        //[0,8]s0r + s2r - 2nd stages of r4 bfly
         o0i = sfadd(v0i, v2i)        //[0,8]s0i + s2i
      }  {
         k = add(k, alogn)            //[0,8]incrmeent pre-bit reverse counter
         o1r = sfadd(v1r, v3i)        //[0,9]s1r + s3i  (s1 - j.s3)
         o1i = sfsub(v1i, v3r)        //[0,9]s1i - s3r
         u0iu0r=memd(ptr_x+r<<#3)     //[1,0] load leg 0 of r4 bfly
      } {
         o2r = sfsub(v0r, v2r)        //[0,10]s0r - s2r
         o2i = sfsub(v0i, v2i)        //[0,10]s0i - s2i
         u1iu1r=memd(ptr_x1+r<<#3)    //[1,1] load leg 1 of r4 bfly
      } {
         o3r = sfsub(v1r, v3i)        //[0,11s1r - s3i
         o3i = sfadd(v1i, v3r)        //[0,11s1i + s3r
         u2iu2r=memd(ptr_x2+r<<#3)    //[1,2]load leg 2 of r4 bfly
      }:endloop0
      {  memd(ptr_y++#2<<3)= o0io0r   //[0,12]store leg 0 of r4 bfly
         memd(ptr_y+#1<<3) = o1io1r   //[0,12]store leg 1 of r4 bfly
         nop
      } {
         memd(ptr_y++#2<<3)= o2io2r   //[0,13]store leg 2 of r4 bfly
         memd(ptr_y+#1<<3) = o3io3r   //[0,13]store leg 3 of r4 bfly
         jump .L_main                 //jump to rest of fft
      }
/* ==================================================================== */
.L_r2:
      {  u0iu0r=memd(ptr_x+#0<<3)     //[0,0]@0 load leg 0 of r4 bfly
         alogn = lsl(#4, logn)        //setup bit reverse increment
         ptr_x2 = addasl(ptr_x, n, #2)//setup i+n/2 input
      } {
         u1iu1r=memd(ptr_x+n<<#2)     //[0,1]@0 load leg 1 of r4 bfly
         u2iu2r=memd(ptr_x+#1<<3)     //[0,1]@1 load leg 2 of r4 bfly
         ptr_y1 = addasl(ptr_y, n,#2) //setup output j+n/2
      } {
         u3iu3r=memd(ptr_x2+#1<<3)    //[0,2]@1 load leg 3 of r4 bfly
         r = brev(alogn)              //[0,2]create bit reversed index
         k = add(alogn,alogn)         //[0,2]incrmeent pre-bit reverse counter
         loop0(.L_fft2, n_4)          //[0,2]set up loop0 run n/4 times
      } {
         o0r = sfadd(u0r, u1r)        //[0,3]x0r + x1r - 1st stages of r4 bfly
         o0i = sfadd(u0i, u1i)        //[0,3]x0i + x1i
      }  {
         ptr_x1 = add(ptr_x, #8)      //setup input ptr i+1
         ptr_x3= add(ptr_x2, #8)      //setup input ptr i+n/2+1
         o1r = sfsub(u0r, u1r)        //[0,4]x0r - x1r
         o1i = sfsub(u0i, u1i)        //[0,4]x0i - x1i
      }
/* ==================================================================== */
      .balign 64
.L_fft2:
      {  o2r = sfadd(u2r, u3r)        //[0,5]x2r + x3r
         o2i = sfadd(u2i, u3i)        //[0,5]x2i + x3i
         u0iu0r=memd(ptr_x+r<<#3)     //[1,0]@0 load leg 0 of r4 bfly
         nop
      } {
         o3r = sfsub(u2r, u3r)        //[0,6]x2r - x3r
         o3i = sfsub(u2i, u3i)        //[0,6]x2i - x3i
         u1iu1r=memd(ptr_x2+r<<#3)    //[1,1]@0 load leg 1 of r4 bfly
         u2iu2r=memd(ptr_x1+r<<#3)    //[1,1]@1 load leg 2 of r4 bfly
      } {
         memd(ptr_y++#2<<3)= o0io0r   //[0,7]@0 store leg 0 of r4 bfly
         u3iu3r=memd(ptr_x3+r<<#3)    //[1,2]@1 load leg 3 of r4 bfly
         r = brev(k)                  //[1,2 create bit reversed index
         k = add(k, alogn)            //[1,2 incrmeent pre-bit reverse counter
      } {
         memd(ptr_y+#-1<<3)= o1io1r   //[0,8]@1 store leg 1 of r4 bfly
         memd(ptr_y1++#2<<3)= o2io2r  //[0,8]@0 store leg 2 of r4 bfly
         o0r = sfadd(u0r, u1r)        //[1,3]x0r + x1r - 1st stages of r4 bfly
         o0i = sfadd(u0i, u1i)        //[1,3]x0i + x1i
      }  {
         memd(ptr_y1+#-1<<3)= o3io3r  //[0,9]@1 store leg 3 of r4 bfly
         o1r = sfsub(u0r, u1r)        //[1,4]x0r - x1r
         o1i = sfsub(u0i, u1i)        //[1,4]x0i - x1i
         nop
      }:endloop0
/* ==================================================================== */
      {  o2r = sfadd(u2r, u3r)        //[1,5]x2r + x3r
         o2i = sfadd(u2i, u3i)        //[1,5]x2i + x3i
         memd(ptr_y++#2<<3)= o0io0r   //[1,5]@0 store leg 0 of r4 bfly
         nop
      } {
         memd(ptr_y+#-1<<3)= o1io1r   //[1,6]@1 store leg 1 of r4 bfly
         o3r = sfsub(u2r, u3r)        //[1,6]x2r - x3r
         o3i = sfsub(u2i, u3i)        //[1,6]x2i - x3i
         nop
      } {
         memd(ptr_y1++#2<<3)= o2io2r  //[1,7]@0 store leg 2 of r4 bfly
         nop
      } {
         memd(ptr_y1+#-1<<3)= o3io3r  //[1,8]@1 store leg 3 of r4 bfly
         nop
      }
/* ==================================================================== */
.L_main:
      {  logn_ = memw(sp+#48)         //restore log n
         n_ = memw(sp+#56)            //restore n
         nk = #32                     //for r4 data skip = 4 elements
      } {
         wi = memw(sp+#60)            //restore twiddle pointer
      } {
         n_4= lsr(n_, #2)             //n/4
         fmpy2 = asl(nk, #18)         //fmpy2 = ##0x00800000 add 1 to exponent
      } {
         logn_ = sub(#30, logn_)      //use log4(n) to setup loop count
         wtop = addasl(wi, n_, #2)    //w + n/2 * 8 - top of twiddle array
         if( p0) nw = n_              //if r4 twiddle skip n
         if(!p0) nw = add(n_, n_)     //if r2 twiddle skip 2n
      } {
         n_4= add(n_4, #-1)           //correct for pipeline
         if(!p0) nk = #16             //if r2 data skip = 2
      } {
         memw(sp+#64) = wtop          //save top of twiddle array
         wtop = sub(wtop, nw)         //correct for pipeline
         logn_ = lsr(logn_, #1)       //compute output loop count
         memw(sp+#72) = nw            //spill nw
      }  {
         memw(sp+#56) = n_4           //spill n/4
         yi = memw(sp+#52)            //restore output data ptr
         Mnk = nk                     //put nk into modifir reg
         nop
      } {
         w1iw1r = memd(wi+#1<<3)      //ealry load w from tw table
         memw(sp+#68) = nk            //spill data skip nk
         nk3 = addasl(nk, nk, #1)     //compute 3*nk for ptr management
         loop1(.L_fft_loop, logn_)    //setup outer loop for  number of passes
      }
/* ==================================================================== */
.L_fft_loop:
      {  n_4= memw(sp+#56)          //[P,0]restore n/4 - 1
         yo = yi                    //[0,0]copy output ptr for in place store
         x0ix0r = memd(yi++Mnk)     //[0,0]load 1st leg of r4 bfly
         nop
      } {
         Mnw = nw                   //[P,1]copy nw into modifier reg
         x1ix1r = memd(yi++Mnk)     //[0,1]load 1st leg of r4 bfly
      } {
         x2ix2r = memd(yi++Mnk)     //[0,2]load 2nd leg of r4 bfly
         y1r = add(x0r, fmpy2)      //[0,2]y1r= x0r * 2.0
      }  {
         loop0(.L_r4_loop, n_4)     //[P,3]set up inner loop
         x3ix3r = memd(yi++#1<<3)   //[0,3]load 3rd leg of r4 bfly
         y1i = add(x0i, fmpy2)      //[0,3]y1i= x0i * 2.0
      } {
         y3r = add(x2r, fmpy2)      //[0,4]y3r = 2.0 * x2r
         x0r += sfmpy(x1r, w1r)     //[0,4]x0r += x1r * w1r
         x0i += sfmpy(x1r, w1i)     //[0,4]x0i += x1r * w1i
         nop
      } {
         y3i = add(x2i, fmpy2)      //[0,5]y3i = 2.0 * x2i
         x2r += sfmpy(x3r, w1r)     //[0,5]x2r += x3r * w1r
         x2i += sfmpy(x3r, w1i)     //[0,5]x2i += x3r * w1i
      } {
         p1 = cmp.eq(wi, wtop)      //[0, 6]wtop = ptr_w + n/2 - nw
         x0r -= sfmpy(x1i, w1i)     //[0, 6]x0r -= x1i * w1i
         x0i += sfmpy(x1i, w1r)     //[0, 6]x0i += x1i * w1r
         w2iw2r = memd(wi++Mnw)     //[0, 6]load w^2 from tw table
      } {
         x2r -= sfmpy(x3i, w1i)     //[0, 7]x2r -= x3i * w2i
         x2i += sfmpy(x3i, w1r)     //[0, 7]x2i += x3i * w2r
      }  {  
         z1r = sfsub(y1r, x0r)      //[0, 8]y1r_ = y1r - x0r
         z1i = sfsub(y1i, x0i)      //[0, 8]y1i_ = y1r - x0i
         y0iy0r = combine(x0i,x0r)  //[0, 8]copy x0 forwards to solve live too long
         if(p1) wi = memw(sp+#60)   //[0,10]conditionally reset twiddle counter
      } {  
         z2r = add(x0r, fmpy2)      //[0, 9]z2r = 2.0 * x0r
         z2i = add(x0i, fmpy2)      //[0, 9]z2r = 2.0 * x0r
         y3r = sfsub(y3r, x2r)      //[0, 9]y3r = y3r - x2r
         y3i = sfsub(y3i, x2i)      //[0, 9]y3i = y3i - x2i
      } {  
         y0r += sfmpy(x2r, w2r)     //[0,10]x0r_ += x2r*w2r
         y0i += sfmpy(x2r, w2i)     //[0,10]x0i_ += x2r*w2i
         if(!p1) yi = sub(yi, nk3)  //[0,10]correct data pointer after r4 butterfly
         w1iw1r = memd(wi+#1<<3)    //[1,1]load w from tw table
      } {
         z3r = add(z1r, fmpy2)      //[0,11]z3r = 2.0 * y1r_
         z3i = add(z1i, fmpy2)      //[0,11]z3r = 2.0 * y1r_
         z1r += sfmpy(y3r, w2i)     //[0,11]y1r_ += y3r * w2i
         z1i -= sfmpy(y3r, w2r)     //[0,11]y1i_ -= y3r * w2r
      } 
/* ==================================================================== */
      .balign 64
.L_r4_loop:
      {  y0r -= sfmpy(x2i, w2i)     //[0,12]x0r_ -= x2i * w2i
         y0i += sfmpy(x2i, w2r)     //[0,12]x0i_ += x2i * w2r
         yo__yo = combine(yo, yi)   //[1,0]copy output ptr for in place store
         x0ix0r = memd(yi++Mnk)     //[1,0] load 1st leg of r4 bfly
      } {  
         z1r += sfmpy(y3i, w2r)     //[0,13]y1r_ += y3i * w2r
         z1i += sfmpy(y3i, w2i)     //[0,13]y1r_ += y3i * w2i
         x1ix1r = memd(yi++Mnk)     //[1, 1]load 1st leg of r4 bfly
         p1 = cmp.eq(wi, wtop)      //[1, 1]wtop = ptr_w + n/2 - nw
      } {  
         z2r = sfsub(z2r, y0r)      //[0,14]z2r = z2r - x0r_
         z2i = sfsub(z2i, y0i)      //[0,14]z2i = z2i - x0i_
         x2ix2r = memd(yi++Mnk)     //[1,2]load 2nd leg of r4 bfly
         y1r = add(x0r, fmpy2)      //[1,2]y1r= x0r * 2.0
      } {  
         z3r = sfsub(z3r, z1r)      //[0,15]z3r = z3r - y1r_
         z3i = sfsub(z3i, z1i)      //[0,15]z3i = z3i + y1i_
         x3ix3r = memd(yi++#1<<3)   //[1,3]load 3rd leg of r4 bfly
         y1i = add(x0i, fmpy2)      //[1,3]y1i= x0i * 2.0
      } {  
         memd(yo_++Mnk) = y0iy0r    //[0,16]store 0th leg of r4 bfly
         y3r = add(x2r, fmpy2)      //[1,4]y3r = 2.0 * x2r
         x0r += sfmpy(x1r, w1r)     //[1,4]x0r += x1r * w1r
         x0i += sfmpy(x1r, w1i)     //[1,4]x0i += x1r * w1i
      } {  
         memd(yo_++Mnk) = z1iz1r    //[0,17]store 1st leg of r4 bfly
         y3i = add(x2i, fmpy2)      //[1,5]y3i = 2.0 * x2i
         x2r += sfmpy(x3r, w1r)     //[1,5]x2r += x3r * w1r
         x2i += sfmpy(x3r, w1i)     //[1,5]x2i += x3r * w1i
      } {  
         x0r -= sfmpy(x1i, w1i)     //[1, 6]x0r -= x1i * w1i
         x0i += sfmpy(x1i, w1r)     //[1, 6]x0i += x1i * w1r
         w2iw2r = memd(wi++Mnw)     //[1, 6]load w^2 from tw table
      } {  
         if( p1) wi = memw(sp+#60)  //[1, 7]reset twiddel ptr after bfly
         if(!p1) yi = sub(yi, nk3)  //[1, 7]update data pointer after butterfly/
         x2r -= sfmpy(x3i, w1i)     //[1, 7]x2r -= x3i * w2i
         x2i += sfmpy(x3i, w1r)     //[1, 7]x2i += x3i * w2r
      } {  
         z1r = sfsub(y1r, x0r)      //[1, 8]y1r_ = y1r - x0r
         z1i = sfsub(y1i, x0i)      //[1, 8]y1i_ = y1r - x0i
         y0iy0r = combine(x0i,x0r)  //[1, 8]copy x0 forwards for pipeline
         memd(yo_++Mnk) = z2iz2r    //[0,20]store 4th leg of bfly
      } {
         y3r = sfsub(y3r, x2r)      //[1, 9]y3r = y3r - x2r
         y3i = sfsub(y3i, x2i)      //[1, 9]y3i = y3i - x2i
         z2r = add(x0r, fmpy2)      //[1, 9]z2r = 2.0 * x0r
         memd(yo_+#0<<3) = z3iz3r   //[0,21]store 3rd leg of r4 bfly
      } {  
         z2i = add(x0i, fmpy2)      //[1,10]z2r = 2.0 * x0r
         y0r += sfmpy(x2r, w2r)     //[1,10]x0r_ += x2r*w2r
         y0i += sfmpy(x2r, w2i)     //[1,10]x0i_ += x2r*w2i
         z3r = add(z1r, fmpy2)      //[1,10]z3r = 2.0 * y1r_
      } {
         w1iw1r = memd(wi+#1<<3)    //[1,11]load w from tw table
         z3i = add(z1i, fmpy2)      //[1,11]z3r = 2.0 * y1r_
         z1r += sfmpy(y3r, w2i)     //[1,11]y1r_ += y3r * w2i
         z1i -= sfmpy(y3r, w2r)     //[1,11]y1i_ -= y3r * w2r
      }:endloop0
/* ==================================================================== */
      {  y0r -= sfmpy(x2i, w2i)     //[1,12]x0r_ -= x2i * w2i
         y0i += sfmpy(x2i, w2r)     //[1,12]x0i_ += x2i * w2r
         nw = memw(sp+#72)          //restore nw
         nk = memw(sp+#68)          //restore nk
      } {  
         z1r += sfmpy(y3i, w2r)     //[1,13]y1r_ += y3i * w2r
         z1i += sfmpy(y3i, w2i)     //[1,13]y1r_ += y3i * w2i
         wtop = memw(sp+#64)        //restore top of twiddle array
         nop
      } {  
         nk = asl(nk, #2)           //update data skip
         nw = lsr(nw, #2)           //update twiddle skip
         yi = memw(sp+#52)          //restore data ptr
         wi = memw(sp+#60)          //retore twiddel ptr
      } {  
         z2r = sfsub(z2r, y0r)      //[1,14]z2r = z2r - x0r_
         z2i = sfsub(z2i, y0i)      //[1,14]z2i = z2i - x0i_
         memd(yo++Mnk) = y0iy0r     //[1,16]store 0th leg of r4 bfly
         nop
      }  {  
         z3r = sfsub(z3r, z1r)      //[1,15]z3r = z3r - y1r_
         z3i = sfsub(z3i, z1i)      //[1,15]z3i = z3i + y1i_
         memd(yo++Mnk) = z1iz1r     //[1,17]store 1st leg of r4 bfly
         w1iw1r = memd(wi+#1<<3)    //[1,1]load w from tw table
      } {  
         memd(yo++Mnk) = z2iz2r     //[1,19]store 4th leg of bfly
         Mnk = nk                   //save nk into mofidier reg
         nk3 = asl(nk3, #2)         //update 3*nk for next iteration
         memw(sp+#68) = nk          //spill nk 
      } {  
         memd(yo+#0<<0) = z3iz3r    //[1,20]store 3rd leg of r4 bfly
         wtop = sub(wtop, nw)       //pre adjust twiddle top for counter
         memw(sp+#72) = nw          //spill twiddle counter
      }:endloop1
	  {
		jump .L_fft2x2_DONE
	  }
/* ==================================================================== */
.L_4_point:
	  {
		 R2 = MEMW(ptr_x+#0)	
		 R6 = MEMW(ptr_x+#16)	
	  }
	  {
		 R4 = MEMW(ptr_x+#8)		
		 R8 = MEMW(ptr_x+#24)	
		 R10 = SFADD(R2,R6)
		 R11 = SFSUB(R2,R6)
	  }
	  {
		 R3 = MEMW(ptr_x+#4)
		 R7 = MEMW(ptr_x+#20)
		 R2 =  SFADD(R4,R8)
		 R6 = SFSUB(R4,R8)	
	  }
	  {
		 R5 = MEMW(ptr_x+#12)
		 R9 = MEMW(ptr_x+#28)
		 R4 =  SFADD(R3,R7)
		 R8 = SFSUB(R3,R7)	
	  }
	  {
		 R3 = SFADD(R5,R9)	
		 R7 = SFSUB(R5,R9)	
	  }
	  {
		 R5 = SFADD(R10,R2)
		 R9 = SFSUB(R10,R2)
	  }
	  {
		 MEMW(ptr_y+#0) = R5
		 MEMW(ptr_y+#16) = R9
		 R2  = SFADD(R4,R3)
		 R10 = SFSUB(R4,R3)
	  }
	  {
		 MEMW(ptr_y+#4) = R2
		 MEMW(ptr_y+#20) = R10
		 R3 = SFADD(R11,R7)
		 R4 = SFSUB(R11,R7)
	  }
	  {
		 MEMW(ptr_y+#8) = R3
		 MEMW(ptr_y+#24) = R4
		 R7 = SFSUB(R8,R6)	
		 R11 = SFADD(R8,R6)
	  }
	  {
		 MEMW(ptr_y+#12) = R7
		 MEMW(ptr_y+#28) = R11
   	  }
/* ==================================================================== */
.falign
.L_fft2x2_DONE:
      {  r17:16 = memd(sp+#0)       //restore r16 & r17
         r19:18 = memd(sp+#8)       //restore r18 & r19
      } {
         r21:20 = memd(sp+#16)      //restore r20 & r21
         r23:22 = memd(sp+#24)      //restore r22 & r23
      }  {
         r25:24 = memd(sp+#32)      //restore r24 & r25
         r27:26 = memd(sp+#40)      //restore r26 & r27
      } {
         dealloc_return             //return to caller
         nop
      }
      .size fft2x2_asm, .-fft2x2_asm
/* ==================================================================== */
/*                                                                      */
/*                       QUALCOMM  QDSP HEXAGON                         */
/*                                                                      */
/*                       Copyright (c) 2022                             */
/*                       All Rights Reserved                            */
/*                                                                      */
/* ==================================================================== */
