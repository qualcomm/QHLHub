/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
   qhdsp_hvx_c1dfft_af_asm_opt.S

@brief
   Assembly code for HVX implementation of radix-4 complex FFT

=============================================================================**/


.text
.p2align 2
.p2align 4,,15
.globl  qhdsp_hvx_c1dfft_af_asm_opt
.type qhdsp_hvx_c1dfft_af_asm_opt, @function

qhdsp_hvx_c1dfft_af_asm_opt:
/* =================================================================== */
//scalar calling registers
#define   cx_in        r0    //packed complex data in ieee float
#define   n            r1    //packed table of twiddle factors
#define   tw           r4    //buffer a - temp storage
#define   buf_b        r3    //buffer b - output buffer
#define   buf_ba       r3:2  //
#define   buf_a        r2    //fft size
#define   mini_tw      r5    //pointer to compressed table
//scalar regs used in loop for stride <= 32
#define   log2n        r7    //odd or even number of radix4 stages
#define   cm4          r6    //used to convert complex to real buffers
#define   one          r9    //multiply by 1 to convert from sf to qf32
#define   df           r22   //pointer to vector splat table
#define   shuf_ctrl1   r7    //2*jth shuffle control stage
#define   shuf_ctrl2   r6    //2*jth+1 shuffle control stage
#define   n4           r8    //pre compute 4*n
#define   instep       M0    //increment for vmem read
#define   R_3n4        r9    //skip back value 32 - 3*n/4 floats
#define   it           r10   //inner loop count
#define   nk           r11   //loop count
#define   ni           r12   //*loop count
#define   rbuf_o       r13   //real output buffer pointer
#define   ibuf_o       r14   //imag output buffer pointer
#define   rbuf_i       r15   //real input buffer pointer
#define   ibuf_i       r16   //imag input buffer pointer
#define   tw_in        r17   //twiddle factor pointer
//scalar regs used in loop for stride > 32
#define   twiddle_step r6    //*value to increment through tables
#define   nj           r7    //inner loop count for >32 bfly stride loop
#define   nj_twiddle_step r7:6
#define   j4           r19   //stride size at stage j *4
#define   in_inc       M1    //input increment bytes
#define   R_n          r9    //skip value on input in last loop per stage
#define   logn         r18   //log2(n)
#define   jmax         r19   //maximum butterfly size
#define   jmax2        r20   //jmax/2
#define   I_3n4        r20   //skip back on input ptr stages bfly size > 32
#define   R_n4         r21   //update ptr in between stages if bfly > 32
#define   s1i_s1r      r23:22//w**i scalar for compresed twiddle factors
#define   s2i_s2r      r23:22//w**2i scalar for compresed twiddle factors
#define   s3i_s3r      r23:22//w**3i scalar for compresed twiddle factors
#define   s1i          r23   //Im w**i scalar for compresed twiddle factors
#define   s2i          r23   //Im w**i scalar for compresed twiddle factors
#define   s3i          r23   //Im w**i scalar for compresed twiddle factors
#define   s1r          r22   //Re w**i scalar for compresed twiddle factors
#define   s2r          r22   //Re w**i scalar for compresed twiddle factors
#define   s3r          r22   //Re w**i scalar for compresed twiddle factors
//scalar registers used during final r2 or r4 pass
#define   R_n2         r9    //ptr jumpt between butterflys
#define   buf_o        r13   //output buffer
#define   bufn_o       r14   //output buffer + n/2
#define   ninstep      M1    //input buffer 32 - n/2 skip between bflys
#define   n2           r3    //n*2
#define   n3           r0    //n*3
#define   n_3          r13    //n*3
#define   buf2n_o      r10   //buffer + n/4
#define   buf3n_o      r11   //buffer + 3n/4
//Vector register allocation
#define   vone         v0    //ieee 1.f splat for converting sf to qf32
#define   vzero        v0    //ieee 0.f to create a vector of zeros
#define	  vsplat4n     v26   //controls for variable splat size for bfly < 32
#define   xr0          v1    //real[i]
#define   xr1          v2    //real[i+n/4]
#define   xr2          v27    //real[i+n/2]
#define   xr3          v28    //real[i+3n/4]
#define   xi0          v3    //real[i]
#define   xi1          v29    //real[i+n/4]
#define   xi2          v30    //real[i+n/2]
#define   xi3          v31    //real[i+3n/4]
#define   yr0          v10   //1st butterfly output
#define   yi0          v11   //1st butterfly output
#define   yi0_         v15   //1st butterfly output copy of yi0
#define   yi0_yr0      v11:10//1st butterfly output
#define   yr1          v9    //1st butterfly output
#define   yi1          v12   //1st butterfly output
#define   yr2          v13   //1st butterfly output
#define   yi2          v14   //1st butterfly output
#define   yr3          v15   //1st butterfly output
#define   yi3          v2    //1st butterfly output
#define   wr0          v10   //Re w**2*i
#define   wi0          v11   //Im w**2*i
#define   wr2          v22   //Re w**2*i
#define   wi2          v21   //Im w**2*i
#define   wr1          v18   //Re w**i
#define   wi1          v19   //Im w**i
#define   wr3          v22   //Re w**3*i
#define   wi3          v8    //Im w**3*i
#define   pr1          v20   //2nd butterfly output
#define   pi1          v23   //2nd butterfly output
#define   pr3          v23   //2nd butterfly output
#define   pi3          v14   //2nd butterfly output
#define   pr2          v4    //2nd butterfly output
#define   pi2          v24   //2nd butterfly output
#define   pr10         v5    //y1 * w2 products
#define   pr11         v16   //y1 * w2 products
#define   pi10         v6    //y1 * w2 products
#define   pi11         v7    //y1 * w2 products
#define   pr30         v6    //y3 * w3 products
#define   pr31         v7    //y3 * w3 products
#define   pi30         v9    //y3 * w3 products
#define   pi31         v5    //y3 * w3 products
#define   pr20         v13   //y2 * w1 products
#define   pr21         v25   //y2 * w1 products
#define   pi20         v9    //y2 * w1 products
#define   pi21         v10   //y2 * w1 products
#define   zr0          v21   //output real[i]
#define   zi0          v20   //output imag[i]
#define   zr2          v19   //output real[i+n/4]
#define   zi2          v25   //output imag[i+n/4]
#define   zr1          v17   //output real[i+n/2]
#define   zi1          v16   //output imag[i+n/2]
#define   zr3          v15   //output real[i+3n/4]
#define   zi3          v18   //output imag[i+3n/4]
#define   PV(VSRC)    .word (0x1DFFE020+VSRC)
#define   PS(SSRC)    .word (0x1DFFE100+SSRC)
/* ================================================================================ */
            .balign 64
           {  allocframe(#56)                      //allocate 56bytes of stack memory
              instep = n                           //increment input by n/4
              n4 = asl(n, #2)                      //compute 4*n to simplify later
              nop                                  //pad
           } {
	      n_3 = mpyi(n,  #3)                    //create 3*n
	      r2 = r4
	      r4 = r2
	   } {
	      mini_tw =  addasl(tw, n_3, #2)
	   } {
              memd(sp+#0) = r17:16                 //save r16,r17
              memd(sp+#24) = r23:22                //save r22, r23
              ni = lsr(n, #6)                      //[P,0]n/64
              one = #0x3f800000                    //[P,2]1.f
           } {
              memd(sp+#32) = r25:24                //save r18,r19
              memd(sp+#8) = r19:18                 //save r18,r19
              logn = ct0(n)                        //log2(n)
              vone = vsplat(one)                   //[P,3]replicate 1.f across vreg
           } {
              p3 = sp1loop0(.L_loop_c2r, ni)       //[P,1] for(i=0; i < n/4; i+=instep
              p2 = tstbit(logn, #0)                //is last stage radix2?
              log2n = add(logn, #-1)               //determine number of radix4 iterations
              memd(sp+#16) = r21:20                //save r20 r21
           } {
              xi0.tmp  = vmem(cx_in+#1)            //[0,0]#1ibuf_i += instep_a;
              xi0.qf32 = vmpy(vone.sf, xi0.sf)     //[0,0]sf -> qf32
              p0 = tstbit(log2n, #1)               //is num radix4 iterations odd or even?
              df = tw                              //ptr to splat tables
           } {
              cm4 = #-4                            //[P,4]shuffle grops of 4 bytes
              xr0.tmp  = vmem(cx_in++#2)           //[0,1]#0 complex in ++ bank even
              xr0.qf32 = vmpy(vone.sf, xr0.sf)     //[0,1]sf-> qf32
              if(p0) buf_ba = combine(buf_a, buf_b)//conditional reverse buf and output
           } {
              p0 = cmp.eq(n,#128)                  //alternate buffers if n=128 (so that final output is in output_buff)
              if(p0.new) buf_b = buf_a
              if(p0.new) buf_a = buf_b
           }
           {
              rbuf_o = buf_a                       //[P,1]output buf for block real and imag
              ibuf_o = addasl(buf_a, n, #2)        //[P,1]setup output buffer complex to real
              xr1.tmp  = vmem(cx_in++#1)           //[0,2]#0 inc comple buf by 16 even bank
              xr1.qf32 = vmpy(vone.sf, xr1.sf)     //[0,2]sf->qf32
           } {
              vsplat4n = #0                        //splat controls stage 0 - identity
              rbuf_i = buf_a                       //set block real buffer up
              ibuf_i = add(buf_a, n4)              //set block imag buffer up
              tw_in = add(tw, #256)                //init twiddle factor ptr for < 32 bflys
           }
/* ================================================================================ */
            .balign 64
.L_loop_c2r:
           {  xi1.tmp  = vmem(cx_in++#1)           //[0,3]#1 increment through cx data
              xi1.qf32 = vmpy(vone.sf, xi1.sf)     //[0,2]convert sf->qf32
              yi0_yr0 = vdeal(xi0, xr0, cm4)       //[0,3]convert packed complex to real/imag
              vmem(rbuf_o++#1) = yr0.new           //[0,3]#0 save qf32 real
           } {
              vmem(ibuf_o++#1) = yi0               //[0,4]#0 save qf32 imag
              xi0.tmp  = vmem(cx_in+#1)            //[1,0]#1 read 16 complex
              xi0.qf32 = vmpy(vone.sf, xi0.sf)     //[1,0]convert sf -> qf32
              if(!p3) nk = ni                      //setup up loop count, hoist from next block
           } {
              yi0_yr0 = vdeal(xi1, xr1, cm4)       //[0,5]convert packed complex to real/imag
              vmem(rbuf_o++#1) = yr0.new           //[0,5]#1 save real qf32 values
              xr0.tmp  = vmem(cx_in++#2)           //[1,1]#0 read 16 complex packed
              xr0.qf32 = vmpy(vone.sf, xr0.sf)     //[1,1]converet sf->qf32 real
           } {
              vmem(ibuf_o++#1) = yi0               //[0,6]#1 save imag block values
              xr1.tmp  = vmem(cx_in++#1)           //[1,2]#0 read 16 complex values
              xr1.qf32 = vmpy(vone.sf, xr1.sf)     //[1,2] convert sf->qf32 real
              if(!p3)shuf_ctrl1 = #-4              //setup up shuffle block size
           }:endloop0
/* ================================================================================ */
           {  n3 = mpyi(n,  #3)                    //create 3*n
              xr0 = vmem(rbuf_i++instep)           //[0, 0] load real[i]
              p3 = sp1loop0(.L_loop_ij, nk)        //setup first loop
              p0 = cmp.gt(n,#128)                  //To check if n>128 or not
           } {
              dcfetch(mini_tw+#0)                  //prefetch compressed twiddle factors
              vzero = #0                           //Set vzero as a vector of zeros, to be used in later computations
              if(!p0) jump .L_size_less_than_256   //Seperate program execution for n<=128 
              p0 = cmp.eq(n,#64)                   //To check if n==64 or not
           } {
              xi0 = vmem(ibuf_i++instep)           //[0, 1]imag[i]
              shuf_ctrl2 = #-8                     //setup second shuffle size
              R_3n4 = sub(#128, n3)                //128 - 3*n
              rbuf_o = buf_b                       //[P, 3]setup output real buffer
           } {
              xr1 = vmem(rbuf_i++instep)           //[0, 2]load real[i+n/4]
              ibuf_o = add(buf_b, n4)              //[P, 3]setup output imag buffer
              ni = lsr(n, #7)                      // inner loop count n/128
              dcfetch(mini_tw+#64)                 //prefetch compressed twiddle factors
           } {
              jmax = mux(p2, #7, #8)               //final stages computation
              it = ni;                             //initilize inner loop count
              xi1 = vmem(ibuf_i++instep)           //[0, 3]imag[i+n/4]
              p0 = !cmp.eq(r0,r0)                  //[0,3]disable inner loop control
           }
/* ================================================================================ */
            .balign 64
.L_loop_ij:
           {  xr2.cur = vmem(rbuf_i++instep)       //[0,30]real[i+n/2]
              yr0.qf32 = vadd(xr0.qf32, xr2.qf32)  //[0,30]butterfly 0
              it = add(it, #-1)                    //[0,30]update virtual inner loop
           } {
              xi2.cur = vmem(ibuf_i++instep)       //[0,31]image[i+n/2]
              yi0.qf32 = vadd(xi0.qf32, xi2.qf32)  //[0,31]butterfly 0
              p1 = p0                              //[0,31]fwd virtual inner loop to output
           } {
              xr3.cur = vmem(rbuf_i+#0)            //[0,32]rbuf_i += instep;
              yr1.qf32 = vadd(xr1.qf32, xr3.qf32)  //[0,32]butterfly 1
              rbuf_i = add(rbuf_i, R_3n4)          //[0,32]reset real ptr and increment by 32
              p0 = cmp.eq(it, #0)                  //[0,32]virtual inner looop completed?
           } {
              xi3.cur = vmem(ibuf_i+#0)            //[0,33]imag[i+3n/4]
              yi1.qf32 = vadd(xi1.qf32, xi3.qf32)  //[0,33]butterfly 1
              ibuf_i = add(ibuf_i, R_3n4)          //[0,33]reset imag ptr and incrmeent by 32
           } {
              wr2.tmp = vmem(tw_in++#1)            //[0,34]load real W**2i
              wr2 = vdelta(wr2, vsplat4n)          //[0,34]splat twiddles per stage needs
              pr1.qf32 = vsub(yr0.qf32, yr1.qf32)  //[0,34]bufferfly stage 2, 0
           } {
              wi2.tmp = vmem(tw_in++#1)            //[0,35]load imag W**2i
              wi2 = vdelta(wi2, vsplat4n)          //[0,35]splat twiddles per stage needs
              pi1.qf32 = vsub(yi0.qf32, yi1.qf32)  //[0,35]bufferfly stage 2, 0
           } {
              if(p3) vmem(rbuf_o++#2) = zr1        //[0,36]save real[i+n/4]
              pr10.qf32 = vmpy(wr2.qf32, pr1.qf32) //[0,36]Re w**2i * Re p1
              yr2.qf32 = vsub(xr0.qf32, xr2.qf32)  //[0,36]butterfly 0
           } {
              if(p3) vmem(ibuf_o++#2) = zi1        //[0,37] ibuf_o -= outstep;
              pr11.qf32 = vmpy(wi2.qf32, pi1.qf32) //[0,37]Im w**2i * Im p1
              yi2.qf32 = vsub(xi0.qf32, xi2.qf32)  //[0,37]butterfly 0
           } {
              if(p3) vmem(rbuf_o++#1) = zr3        //[0,38]save Real[i+3n/4]
              pi10.qf32 = vmpy(wr2.qf32, pi1.qf32) //[0,38]Re w**2i * Im p1
              yr3.qf32 = vsub(xr1.qf32, xr3.qf32)  //[0,38]butterfly 1
           } {
              if(p3) vmem(ibuf_o++#1) = zi3        //[0,39]save Imag[i+3n/4]
              pi11.qf32 = vmpy(wi2.qf32, pr1.qf32) //[0,39]Im w**2i * Re p1
              yi3.qf32 = vsub(xi1.qf32, xi3.qf32)  //[0,39]butterfly 1
              nop
           } {
              if(p1)rbuf_o = buf_b                 //[0,39]re-init Re output buffer
              if(p1)ibuf_o = add(buf_b, n4)        //[0,39]re-init Im output buffer
              zr1.qf32 = vsub(pr10.qf32,pr11.qf32) //[0,40]bufferfly stage 2, 2
           } {
              zi1.qf32 = vadd(pi10.qf32,pi11.qf32) //[0,41]butterfly stage 2, 2
              wr1.tmp = vmem(tw_in++#1)            //[0,41]load twiddle factor Re W**i
              wr1 = vdelta(wr1, vsplat4n)          //[0,41]splat twiddles per stage needs
           } {
              pi2.qf32 = vsub(yi2.qf32, yr3.qf32)  //[0,42]butterfly stage 2, 1
              wi1.tmp = vmem(tw_in++#1)            //[0,42]load twiddle factor Im W**i
              wi1 = vdelta(wi1, vsplat4n)          //[0,42]splat twiddles per stage needs
           } {
        if(p1)shuf_ctrl1=add(shuf_ctrl2,shuf_ctrl2)//[0,43]update 1st shuffle block size
              pr2.qf32 = vadd(yr2.qf32, yi3.qf32)  //[0,43]butterfly stage 2, 1
           } {
        if(p1)shuf_ctrl2=add(shuf_ctrl1,shuf_ctrl1)//[0,44]update 2nd shuffle block size
              pr3.qf32 = vsub(yr2.qf32, yi3.qf32)  //[0,44]butterfly stage 2, Re 3
              pr21.qf32 = vmpy(wi1.qf32, pi2.qf32) //[0,44]multiply by W**i
           } {
              pr20.qf32 = vmpy(wr1.qf32, pr2.qf32) //[0,45]multiply by W**i
              pi3.qf32 = vadd(yi2.qf32, yr3.qf32)  //[0,45]butterfly stage 2, Im 3
           } {
              pi20.qf32 = vmpy(wr1.qf32, pi2.qf32) //[0,46]multiply by W**i
              zr0.qf32 = vadd(yr0.qf32, yr1.qf32)  //[0,46]0th real output of butterfly
              wr3.tmp = vmem(tw_in++#1)            //[0,46]load butterfly W**3i
              wr3 = vdelta(wr3, vsplat4n)          //[0,46]splat twiddles per stage needs
           } {
              pi21.qf32 = vmpy(wi1.qf32, pr2.qf32) //[0,47]multiply by W**i
              zr2.qf32 = vsub(pr20.qf32, pr21.qf32)//[0,47]output  of 2nd butterfly
              wi3.tmp = vmem(tw_in++#1)            //[0,47]load butterfly W**3i
              wi3 = vdelta(wi3, vsplat4n)          //[0,47]splat twiddles per stage needs
           } {
              pr30.qf32 = vmpy(wr3.qf32, pr3.qf32) //[0,48]spare slot for add/store
              zi0.qf32 = vadd(yi0.qf32, yi1.qf32)  //[0,48]output  of 0th butterfly
              if(p0)vsplat4n = vmem(df++#1)        //[0,48]read next splat controls
              nop
           } {
              pr31.qf32 = vmpy(wi3.qf32, pi3.qf32) //[0,49]w**3i* pi3
              zi2.qf32 = vadd(pi20.qf32, pi21.qf32)//[0,49]imag[i+n/2]
              if(p0)buf_a = buf_b                  //[0,49]reverse in and out buffers
              if(p0)buf_b = buf_a                  //[0,49]reverse in and out buffers
           } {
              pi30.qf32 = vmpy(wr3.qf32, pi3.qf32) //[0,50]multiply by W**3i
              vshuff(zr2, zr0, shuf_ctrl1)         //[0,50]shuffle xr1, xr0 groups of size j
           } {
              pi31.qf32 = vmpy(wi3.qf32, pr3.qf32) //[0,51]multiply by W**3i
              vshuff(zi2, zi0, shuf_ctrl1)         //[0,51]deal xi1, xi0 across j
              if(p0)rbuf_i = buf_a                 //[0,51]reinitialize R input buffer
              if(p0)ibuf_i = add(buf_a, n4)        //[0,51]reinitialize I input buffer
           } {
              zr3.qf32 = vsub(pr30.qf32, pr31.qf32)//[0,52]3rd output of 2nd stage butterfly
              xr0 = vmem(rbuf_i++instep)           //[1,22]load 0th input to bflys ibuf_i += n/4
           } {
              zi3.qf32 = vadd(pi30.qf32, pi31.qf32)//[0,53]3rd output of 2nd stage butterfly
              xi0 = vmem(ibuf_i++instep)           //[1,23] ibuf_i[0];
           } {
              if(p0)tw_in = add(tw, #256)          //[0,54]reset twiddle poiter
              vshuff(zr3, zr1, shuf_ctrl1)         //[0,54]shuffle Re output 3 and 2 blocks of j
              xr1 = vmem(rbuf_i++instep)           //[1,24]rbuf_i[n/4]
           } {
              vshuff(zi3, zi1, shuf_ctrl1)         //[0,55]shuffle Im output 3 and 2 blocks of j
              xi1 = vmem(ibuf_i++instep)           //[1,25]ibuf_i[n/4]
              nop
           } {
              vshuff(zr1, zr0, shuf_ctrl2)         //[0,56]shuffle Re output 1 and 0 blocks j/2
              vmem(rbuf_o++#2) = zr0.new           //[0,56]save rbuf_o[0]
              nop
              nop
           } {
              vshuff(zi1, zi0, shuf_ctrl2)         //[0,57]shuffle Im output 1 and 0 blocks j/2
              vmem(ibuf_o++#2) = zi0.new           //[0,57]save ibuf_o[0]
              nop
              nop
           } {
              vshuff(zr3, zr2, shuf_ctrl2)         //[0,58]shuffle Re output 3 and 2 blocks of j
              vmem(rbuf_o++#-1) = zr2.new          //[0,58]rbuf_o[2]
              nop
              nop
           } {
              if(p0) it = ni                       //[0,59]reset inner virtual loop
              vshuff(zi3, zi2, shuf_ctrl2)         //[0,59]shuffle Re output 3 and 2 blocks of j
              vmem(ibuf_o++#-1) = zi2.new          //[0,59]ibuf_o[2]
              nop
           }:endloop0                              //end i} end j
            .balign 64
.L_loop_j:                                         //modified final iteration only 1 shuffle 16
           {  xr2.cur = vmem(rbuf_i++instep)       //[0,30]rbuf_i[n/2]
              yr0.qf32 = vadd(xr0.qf32, xr2.qf32)  //[0,30]butterfly Re 0,0
              it = add(it, #-1)                    //[0,30]update virtual inner loop
           } {
              xi2.cur = vmem(ibuf_i++instep)       //[0,31]ibuf_i[n/2]
              yi0.qf32 = vadd(xi0.qf32, xi2.qf32)  //[0,31]butterfly Im 0,0
              p1 = p0                              //[0,31]fwd virtual loop condition to output
           } {
              xr3.cur = vmem(rbuf_i+#0)            //[0,32]rbuf_i[3*n/4]
              yr1.qf32 = vadd(xr1.qf32, xr3.qf32)  //[0,32]butterfly Re 0,1
              rbuf_i = add(rbuf_i, R_3n4)          //[0,32]Re skip back to next butterfly
              p0 = cmp.eq(it, #0)                  //[0,32]virtual inner looop completed?
           } {
              xi3.cur = vmem(ibuf_i+#0)            //[0,33]ibuf_i[3*n/4]
              yi1.qf32 = vadd(xi1.qf32, xi3.qf32)  //[0,33]butterfly Im 0,1
              ibuf_i = add(ibuf_i, R_3n4)          //[0,33]Im skip back to next butterfly
           } {
              wr2.tmp = vmem(tw_in++#1)            //[0,34]read Re Wi**2
              wr2 = vdelta(wr2, vsplat4n)          //[0,34]splat twiddles for j=16
              pr1.qf32 = vsub(yr0.qf32, yr1.qf32)  //[0,34]butterfly Re 1,0
           } {
              wi2.tmp = vmem(tw_in++#1)            //[0,35]read Im Wi**2
              wi2 = vdelta(wi2, vsplat4n)          //[0,35]splat twiddles for j=16
              pi1.qf32 = vsub(yi0.qf32, yi1.qf32)  //[0,35]butterfly Im 1,0
           } {
              vmem(rbuf_o++#2) = zr1               //[0,36]store rbuf_o[1]
              pr10.qf32 = vmpy(wr2.qf32, pr1.qf32) //[0,36]multply output by Re Wi**2
              yr2.qf32 = vsub(xr0.qf32, xr2.qf32)  //[0,36]butterfly Re 0,2
           } {
              vmem(ibuf_o++#2) = zi1               //[0,37]store ibuf_o[1]
              pr11.qf32 = vmpy(wi2.qf32, pi1.qf32) //[0,37]multply output by Im Wi**2
              yi2.qf32 = vsub(xi0.qf32, xi2.qf32)  //[0,37]butterfly Im 0,2
           } {
              vmem(rbuf_o++#1) = zr3               //[0,38]store rbuf_o[3]
              pi10.qf32 = vmpy(wr2.qf32, pi1.qf32) //[0,38]multply output by Re Wi**2
              yr3.qf32 = vsub(xr1.qf32, xr3.qf32)  //[0,38]butterfly Re 0,1
           } {
              vmem(ibuf_o++#1) = zi3               //[0,39]store ibuf_o[3]
              pi11.qf32 = vmpy(wi2.qf32, pr1.qf32) //[0,39]multply output by Im Wi**2
              yi3.qf32 = vsub(xi1.qf32, xi3.qf32)  //[0,39]butterfly Re 0,3
              in_inc = n                           //hoisted from next block += n/4
           } {
              if(p1)rbuf_o = buf_b                 //[0,39]re-init Re output buffer
              if(p1)ibuf_o = add(buf_b, n4)        //[0,39]re-init Im output buffer
              zr1.qf32 = vsub(pr10.qf32, pr11.qf32)//[0,40]butterfly output Re 1
           } {
              zi1.qf32 = vadd(pi10.qf32, pi11.qf32)//[0,41]butterfly output Im 1
              wr1.tmp = vmem(tw_in++#1)            //[0,41]load twiddle Re Wi
              wr1 = vdelta(wr1, vsplat4n)          //[0,41]expand twiddle for 3rd stage
           } {
              pi2.qf32 = vsub(yi2.qf32, yr3.qf32)  //[0,42]butterfly 1, output Im 2
              wi1.tmp = vmem(tw_in++#1)            //[0,42]load twiddle Im Wi
              wi1 = vdelta(wi1, vsplat4n)          //[0,42]expand twiddle for 3rd stage
           } {
              if(p1)shuf_ctrl1=add(shuf_ctrl2,shuf_ctrl2)//update 1st shuffle
              pr2.qf32 = vadd(yr2.qf32, yi3.qf32)  //[0,43]butterfly 1 output Re 2
              xr0 = vmem(rbuf_i++instep)           //[1,22]rbuf_i[0]
           } {
              pr3.qf32 = vsub(yr2.qf32, yi3.qf32)  //[0,44]butterfly 1 output Re 3
              pr21.qf32 = vmpy(wi1.qf32, pi2.qf32) //[0,44]multiply by Im Wi
              xi0 = vmem(ibuf_i++instep)           //[1,23] ibuf_i[0]
              R_n4= sub(#128, n)                   //hoisted from next block, skip back
           } {
              pr20.qf32 = vmpy(wr1.qf32, pr2.qf32) //[0,45]multiply by Re Wi
              pi3.qf32 = vadd(yi2.qf32, yr3.qf32)  //[0,45]butterfly 1 output Im 3
              xr1 = vmem(rbuf_i++instep)           //[1,24]rbuf_i[n/4]
              if( p0)jmax = sub(logn, jmax)        //hoisted up from epilog
           } {
              pi20.qf32 = vmpy(wr1.qf32, pi2.qf32) //[0,46]multply by Re Wi
              zr0.qf32 = vadd(yr0.qf32, yr1.qf32)  //[0,46]output 0 of butterfly 1
              wr3.tmp = vmem(tw_in++#1)            //[0,46]load Re Wi**3
              wr3 = vdelta(wr3, vsplat4n)          //[0,46]convert to twiddles of stage 3
           } {
              pi21.qf32 = vmpy(wi1.qf32, pr2.qf32) //[0,47]multply by Im Wi
              zr2.qf32 = vsub(pr20.qf32, pr21.qf32)//[0,47]output Re 2 of butterfly 1
              wi3.tmp = vmem(tw_in++#1)            //[0,47]load Im Wi**3
              wi3 = vdelta(wi3, vsplat4n)          //[0,47]convert to twiddles of stage 3
           } {
              pr30.qf32 = vmpy(wr3.qf32, pr3.qf32) //[0,48]multply by Re Wi**3
              zi0.qf32 = vadd(yi0.qf32, yi1.qf32)  //[0,48]output Im 0 of butterfly 1
              xi1 = vmem(ibuf_i++instep)           //[1,25]ibuf_i += instep_a;
              nk = lsr(n, #7)                      //loop count n/128 hoisted from next loop
           } {
              pr31.qf32 = vmpy(wi3.qf32, pi3.qf32) //[0,49]multply by Im Wi**3
              zi2.qf32 = vadd(pi20.qf32, pi21.qf32)//[0,49]output Im 2 of butterfly 1
              if(p0) xr0 = vmem(buf_b+#0)          //[0,10]load xr[0] for next loop
           } {
              if(p0)buf_ba = combine(buf_a,buf_b)  //[0,50]reverse in and out buffers for next loop
              pi30.qf32 = vmpy(wr3.qf32, pi3.qf32) //[0,50]multply by Re Wi**3
              vshuff(zr2, zr0, shuf_ctrl1)         //[0,50]shuff Re output 2, 0 across j=16
              vmem(rbuf_o++#2) = zr0.new           //[0,50]save rbuf_o[0]
           } {
              pi31.qf32 = vmpy(wi3.qf32, pr3.qf32) //[0,51]multply by Im Wi**3
              vshuff(zi2, zi0, shuf_ctrl1)         //[0,51]shuffle Im outputs 2, 0 across j=16
              vmem(ibuf_o++#2) = zi0.new           //[0,51]ibuf_o[0]
           } {
              vmem(rbuf_o++#-1) = zr2              //[0,54]rbuf_o[2]
              zr3.qf32 = vsub(pr30.qf32, pr31.qf32)//[0,52]output Re 3 of butterfly 1
              if(p0)ibuf_i = add(buf_a, n4)        //[0,52]reinitialize I input buffer
           } {
              vmem(ibuf_o++#-1) = zi2              //[0,55]ibuf_o[2]
              zi3.qf32 = vadd(pi30.qf32, pi31.qf32)//[0,53]output Im 3 of butterfly 1
              jmax2= asr(jmax, #1)                 //is number of radix4 stages odd or even?
           } {
              vshuff(zr3, zr1, shuf_ctrl1)         //[0,54]shuffle Outputs Re 3, 1 across j=16
              if( p0)vmem(rbuf_o++#2) = zr1.new    //[0,60]rbuf_o[1]
              twiddle_step = lsr(n3, #5)           //3*n/128 * 4 hoisted from next block
           } {
              vshuff(zi3, zi1, shuf_ctrl1)         //[0,55]shuffle Outputs Im 3, 1 across j=16
              if( p0) j4 = #256                    //hoisted from next block shuffle size = 64
              if( p0) vmem(ibuf_o++#2) = zi1.new   //[0,61] ibuf_o[1]
              if(!p0) jump .L_loop_j               //[0,55]use late branch for loop
           }                                       //end i} end j
/* ================================================================================ */
           {  nj = lsr(n, #8)                      //inner loop count n/256
              vmem(rbuf_o+#0) = zr3                //[0,62] rbuf_o[3] last loop epilog
              p3 = cmp.gt(jmax2, #0)               //is number of radix4 stages more than 3?
           } {
              loop1(.L_loop_j2, jmax2)             //setup final number of stages
              vmem(ibuf_o+#0) = zi3                //[0,63] ibuf_o[3] epilog of previous loop
              R_n = sub(#128, n4)                  //set up skip back for output pntr in next loop
           } {
              if(!p3) jump .L_jgt64                //if radix4 stages used skip to last radix stage
              rbuf_i = add(buf_a, n)               //setup  imag buffer pointer
              xi0 = vmem(ibuf_i++in_inc)           //[0,12] ibuf_i[0]
           }
/* ================================================================================ */
            .balign 64
.L_loop_j2:
           {  xr1 = vmem(rbuf_i++in_inc)           //[0,14]rbuf_i[n/4]
              I_3n4 = sub(j4, n3)                  //setup skip back for input buffer
              instep = j4                          //setup increment to block size
              tw_in = mini_tw                      //initialize twiddle ptr
           } {
              p0 = !cmp.eq(r0,r0)                  //disable predicate
              it = nj;                             //setup inner loop count
              xi1 = vmem(ibuf_i++in_inc)           //[0,16]ibuf_i[n/4]
              p3 = sp1loop0(.L_loop_i2, nk)        //for(i=0; i < n/128; i++) {
           }
/* ================================================================================ */
            .balign 64
.L_loop_i2:                                        //final loop sparse twiddles and shuffle > 32
           {  xr2.cur = vmem(rbuf_i++in_inc)       //[0,22]rbuf_i[n/2]
              yr0.qf32 = vadd(xr0.qf32, xr2.qf32)  //[0,22]butterfly 0, RE 0
              if(!p3)rbuf_o = buf_b                //setup out ptrs on 1st itn.
              if(!p3)ibuf_o = add(buf_b, n4)       //setup out ptrs on 1st itn.
           } {
              xi2.cur = vmem(ibuf_i++in_inc)       //[0,23]ibuf_i[n/2]
              yi0.qf32 = vadd(xi0.qf32, xi2.qf32)  //[0,23]butterfly 0, Im 0
              it = add(it, #-1)                    //[0,23]increment inner loop count
              p1 = p0                              //[0,23]fwd end loop to next ineration
           } {
              xr3.cur = vmem(rbuf_i+#0)            //[0,24]rbuf_i[3n/4]
              yr1.qf32 = vadd(xr1.qf32, xr3.qf32)  //[0,24]butterfly 0, RE 1
              rbuf_i = add(rbuf_i, I_3n4)          //[0,24]skip back to next butterflies
              s2i_s2r = memd(tw_in+#0<<3)          //[0,25]load Wi**2
           } {
              xi3.cur = vmem(ibuf_i+#0)            //[0,25]ibuf_i[3n/4]
              yi1.qf32 = vadd(xi1.qf32, xi3.qf32)  //[0,25]butterfly 0, Output Im 1
              wr2 = vsplat(s2r)                    //[0,25]splat Re Wi**2
              wi2 = vsplat(s2i)                    //[0,25]splat Im Wi**2
           } {
              if(p1) rbuf_o = add(rbuf_o, R_n)     //[0,26]skip back output for next iteration
              pr1.qf32 = vsub(yr0.qf32, yr1.qf32)  //[0,26]butterfly 1, Re output 1
              s1i_s1r = memd(tw_in+#1<<3)          //[0,26]load Wi
           } {
              p0 = cmp.eq(it, #0)                  //[0,27]is inner loop complete?
              pi1.qf32 = vsub(yi0.qf32, yi1.qf32)  //[0,27]butterfly 1, Im output 1
              wr1 = vsplat(s1r)                    //[0,27]splat RE Wi
              wi1 = vsplat(s1i)                    //[0,27]splat Im Wi
           } {
              pr10.qf32 = vmpy(wr2.qf32, pr1.qf32) //[0,28]multiply by Re Wi**2
              yr2.qf32 = vsub(xr0.qf32, xr2.qf32)  //[0,28]butterfly 1, Re output 2
              dcfetch(tw_in+#128)                  //[0,28]prefetch the twiddle factors into L1D
           } {
              pr11.qf32 = vmpy(wi2.qf32, pi1.qf32) //[0,29]multiply by Im Wi**2
              yr3.qf32 = vsub(xr1.qf32, xr3.qf32)  //[0,29]butterfly 0, Re output 3
              ibuf_i = add(ibuf_i, I_3n4)          //[0,29]skip back ptr for Im buf, next bfly
           } {
              pi10.qf32 = vmpy(wr2.qf32, pi1.qf32) //[0,30]multiply by Re Wi**2
              yi2.qf32 = vsub(xi0.qf32, xi2.qf32)  //[0,30]butterfly 0, Im output 2
              if(p0) rbuf_i = add(rbuf_i, R_n4)    //[0,30]skip back on Re-input for next bfly
           } {
              if(p0) ibuf_i = add(ibuf_i, R_n4)    //[0,31]skip back on Im-input for next bfly
              pi11.qf32 = vmpy(wi2.qf32, pr1.qf32) //[0,31]multiply by Im Wi**2
              yi3.qf32 = vsub(xi1.qf32, xi3.qf32)  //[0,31]butterfly 1, output Im 3
              s3i_s3r = memd(tw_in+#2<<3)          //[0,31]load twiddle factors Wi**3
           } {
              pi2.qf32 = vsub(yi2.qf32, yr3.qf32)  //[0,32]butterfly 1, output Im 2
              xr0 = vmem(rbuf_i++in_inc)           //[1,10]rbuf_i[0]
              wr3 = vsplat(s3r)                    //[0,32]splat Re Wi**3
              wi3 = vsplat(s3i)                    //[0,32]splat Im Wi**3
           } {
              if(p1) ibuf_o = add(ibuf_o, R_n)     //[0,32]skip back on Im out ptr for next bfly
              tw_in = add(tw_in, #24)              //[0,32]increment twiddles by 6
              zr0.qf32 = vadd(yr0.qf32, yr1.qf32)  //[0,33]butterfly 1, output Re 0
              vmem(rbuf_o+#0) = zr0.new            //[0,33]save rbuf_o[0]
           } {
              rbuf_o = addasl(rbuf_o, j4, #1)      //[0,34]increment outbuf by n/4
              pr21.qf32 = vmpy(wi1.qf32, pi2.qf32) //[0,34]multiply by Im Wi
              pr2.qf32 = vadd(yr2.qf32, yi3.qf32)  //[0,34]butterfly 1, output Re 2
              xi0 = vmem(ibuf_i++in_inc)           //[1,12]ibuf_i[0]
           } {
              pi20.qf32 = vmpy(wr1.qf32, pi2.qf32) //[0,35]multiply by Re Wi
              zi0.qf32 = vadd(yi0.qf32, yi1.qf32)  //[0,35]butterfly 1, output Im 0
              vmem(ibuf_o+#0) = zi0.new            //[0,35]save ibuf_o[0]
              if(p0) tw_in = mini_tw               //[0,35]are twiddles exhausted?, reset
           } {
              ibuf_o = addasl(ibuf_o, j4, #1)      //[0,36]increment Im out by n/4
              pr20.qf32 = vmpy(wr1.qf32, pr2.qf32) //[0,36]multiply by Re Wi
              pr3.qf32 = vsub(yr2.qf32, yi3.qf32)  //[0,36]butterfly 1, output Re 2
              xr1 = vmem(rbuf_i++in_inc)           //[1,14]rbuf_i[n/4]
           } {
              pi21.qf32 = vmpy(wi1.qf32, pr2.qf32) //[0,37]multiply by Im Wi
              zr1.qf32 = vsub(pr10.qf32, pr11.qf32)//[0,37]butterfly 1, output Re 1
              vmem(rbuf_o+#0) = zr1.new            //[0,37]save rbuf_o[n/4]
              if(p0) it = nj                       //[0,37]if end  of inner loop restart
           } {
              rbuf_o = sub(rbuf_o, j4)             //[0,38]move Re out ptr to next leg of butterfly
              pi31.qf32 = vmpy(wi3.qf32, pr3.qf32) //[0,38]multiply by Im Wi**3
              pi3.qf32 = vadd(yi2.qf32, yr3.qf32)  //[0,38]butterfly 1, output Im 3
              xi1 = vmem(ibuf_i++in_inc)           //[1,16]ibuf_i[n/4]
           } {
              pr30.qf32 = vmpy(wr3.qf32, pr3.qf32) //[0,39]multiply by Re Wi**3
              zi1.qf32 = vadd(pi10.qf32, pi11.qf32)//[0,39]butterfly 1, output Im 1
              vmem(ibuf_o+#0) = zi1.new            //[0,39]save ibuf_o[n/4]
              ibuf_o = sub(ibuf_o, j4)             //[0,39]move Im out ptr to next leg of butterfly
           } {
              pr31.qf32 = vmpy(wi3.qf32, pi3.qf32) //[0,40]multiply by Im Wi**3
              zr2.qf32 = vsub(pr20.qf32, pr21.qf32)//[0,40]butterfly 1, output Re 2
              vmem(rbuf_o+#0) = zr2.new            //[0,40]save rbuf_o[n/2]
              rbuf_o = addasl(rbuf_o, j4, #1)      //[0,40]move Re out ptr to next leg of butterfly
           } {
              pi30.qf32 = vmpy(wr3.qf32, pi3.qf32) //[0,41]multiply by Re Wi**3
              zi2.qf32 = vadd(pi20.qf32, pi21.qf32)//[0,41]butterfly 1, output Im 2
              vmem(ibuf_o+#0) = zi2.new            //[0,41]ibuf_o[n/2]
              ibuf_o = addasl(ibuf_o, j4, #1)      //[0,41]increment output ptr to 3n/4
           } {
              zr3.qf32 = vsub(pr30.qf32, pr31.qf32)//[0,42]butterfly 1, output Re 3
              vmem(rbuf_o++instep) = zr3.new       //[0,42]save rbuf_o[3n/4]
           } {
              zi3.qf32 = vadd(pi30.qf32, pi31.qf32)//[0,43]butterfly 1, output Im 3
              vmem(ibuf_o++instep) = zi3.new       //[0,43]save ibuf_o[3n/4]
           }:endloop0 //end i
/* ================================================================================ */
           {  buf_ba = combine(buf_a, buf_b)       //reverse in and out buffers
              xr0 = vmem(buf_b+#0)                 //[0,10] rbuf_i[0]
              j4 = asl(j4, #2)                     //increase radix 4 shuffle size by 4
              ibuf_i = add(buf_b, n4)              //set up imag buffer
           } {
              mini_tw = add(mini_tw, twiddle_step) //increment mint twiddles to next sequence
              nj_twiddle_step=vlsrw(nj_twiddle_step,#2)//inner loop size/=4 twiddle step /= 4
              rbuf_i = add(buf_a, n)               //inrement real buffer by n/4
              xi0 = vmem(ibuf_i++in_inc)           //[0,12] ibuf_i += n/4;
           }:endloop1                              //end j
/* ================================================================================ */
            .balign 64
.L_jgt64:
           {  ni = lsr(n, #6)                      //loop iterations n/64
              R_n2 = add(n, n)                     //2*n
              ibuf_i = add(buf_a, n4)              //set up imag buf
              if(!p2) jump .L_radix4               //if its not radix2 jump to radix4
           } {
              xr0     = vmem(buf_a+#0)             //[0, 4]rbuf_a[0]
              buf_a = add(buf_a, R_n2)             //incrment to rbuf[n/2]
              p3 = sp1loop0(.L_radix2, ni)         //[0,9] for(i=0; i < n/64; i++
              r23:22 = memd(sp+#24)                //restore r22, r23
           } {
              xi0     = vmem(ibuf_i+#0)            //[0, 5]ibuf_i[0]
              ibuf_i = add(ibuf_i, R_n2)           //increment to ibuf[n/2]
              R_n2 = sub(#128, R_n2)               //set up skip back to next bfly
              instep = R_n2                        //move 2*n into M0
           }
/* ================================================================================ */
            .balign 64
.L_radix2:
           {  xr1.cur  = vmem(buf_a+#0)            //[0,10]ibuf_i[n/2]
              buf_a = add(buf_a, R_n2)             //increment ibuf to ibuf[1]
              yr0.qf32 = vadd(xr0.qf32, xr1.qf32)  //[0,10]Re 0 of butterfly
           } {
              xi1.cur  = vmem(ibuf_i+#0)           //[0,11]ibuf_i[0]
              ibuf_i = add(ibuf_i, R_n2)           //incrment to ibuf[n/2]
              yi0.qf32 = vadd(xi0.qf32, xi1.qf32)  //[0,11]Im 0 of butterfly
           } {
              if(p3) vmem(buf_b++#1) = yi0_        //[0,12]save cx[1]
              yr0.sf = yr0.qf32                    //[0,12]normalize qf32 to IEEE cx 0
              cm4 = #-4                            //set up shuffle for real,imag -> cx
           } {
              if(p3) vmem(bufn_o++#1) = yi1        //[0,13]save cx[n/2 + 1]
              yi0_.sf = yi0.qf32                   //[0,13]normalize qf32 to IEEE cx 1
           } {
              yr1.qf32 = vsub(xr0.qf32, xr1.qf32)  //[0,14]Re 1 of butterfly
              if(!p3) bufn_o = add(buf_b, n4)      //set up output buffer n/2
              xr0     = vmem(buf_a++instep)        //[1, 4]rbuf_i[0]
           } {
              yi1.qf32 = vsub(xi0.qf32, xi1.qf32)  //[0,15]Im 1 of butterfly
              xi0     = vmem(ibuf_i++instep)       //[1, 5]ibuf_i[0]
           } {
              yr1.sf = yr1.qf32                    //[0,16]normalize qf32 to IEEE cx n/2
           } {
              yi1.sf = yi1.qf32                    //[0,17]normalize qf32 to IEEE cx n/2 + 1
           } {
              vshuff(yi0_, yr0, cm4)               //[0,18]shuffle real and imag -> complex 0
              vmem(buf_b++#1) = yr0.new            //[0,18]save cx[0]
           } {
              vshuff(yi1, yr1, cm4)                //[0,19]shuffle real and imag -> complex n/2
              vmem(bufn_o++#1) = yr1.new           //[0,19]save cx[n/2]
           }:endloop0 //end i
           {  r17:16 = memd(sp+#0)                 //restore r17, r16
              vmem(buf_b+#0) = yi0_                //[1,12]save cx[1]
              nop
              nop
           } {
              vmem(bufn_o+#0) = yi1                //[0,13]save cx[n/2 + 1]
              r19:18 = memd(sp+#8)                 //restore r19, r18
              nop
              nop
           } {
              r21:20 = memd(sp+#16)                //restore r21, r20
              dealloc_return                       //restore stack and return
           }
/* ================================================================================ */
            .balign 64
.L_radix4:
           {  ni = lsr(n, #7)                      //setup loop iterations n/128
              instep = n                           //increment n/4
              buf_o = buf_b                        //output buf set up
              rbuf_i= buf_a                        //[0, 5]set up input buffer
           } {
              ibuf_i = add(buf_a, n4)              //setup ptr to imag buffer
              xr0     = vmem(rbuf_i++instep)       //[0, 6]rbuf_i[0]
              r23:22 = memd(sp+#24)                //restore r22, r23
           } {
              p3 = sp1loop0(.L_loop_r4, ni)        //for(i=0; i < n/128; i++
              xi0     = vmem(ibuf_i++instep)       //[0, 7]ibuf[0]
              bufn_o = addasl(buf_o, n, #1)        //output cx buffer n/4
           } {
              xr1      = vmem(rbuf_i++instep)      //[0, 8]ibuf_i[n/4]
              buf2n_o = addasl(bufn_o, n, #1)      //output cx buffer n/2
              n3 = sub(#128, n3)                   //skip back after writing 3rd bfly output
           } {
              ninstep = n3                         //move n3 into M0 reg
              buf3n_o = addasl(buf2n_o, n, #1)     //output cx buffer 3n/4
              xi1      = vmem(ibuf_i++instep)      //[0, 9]rbuf_i[n/4]
           }
/* ================================================================================ */
            .balign 64
.L_loop_r4:
           {  xr2.cur  = vmem(rbuf_i++instep)      //[0,10]ibuf_i[n/2]
              yr0.qf32 = vadd(xr0.qf32, xr2.qf32)  //[0,10]butterfly Re 0,0
           } {
              xr3.cur  = vmem(rbuf_i++ninstep)     //[0,11]rbuf_i[3*n/4]
              yr1.qf32 = vadd(xr1.qf32, xr3.qf32)  //[0,11]butterfly Re 0,1
           } {
              xi2.cur  = vmem(ibuf_i++instep)      //[0,12]ibuf_i[n/2]
              yi0.qf32 = vadd(xi0.qf32, xi2.qf32)  //[0,12]butterfly Im 0,0
           } {
              xi3.cur  = vmem(ibuf_i++ninstep)     //[0,13]ibuf_i[3*n/4]
              yi1.qf32 = vadd(xi1.qf32, xi3.qf32)  //[0,13]butterfly Im 0,1
           } {
              if(p3) vmem(buf2n_o++#1) = zi1       //[0,14]save cx[n/2 + 1]
              zr0.qf32 = vadd(yr0.qf32, yr1.qf32)  //[0,14]butterfly Re 1,0
           } {
              if(p3) vmem(buf3n_o++#1) = zi3       //[0,15]save cx[3n/4 + 1]
              zi0.qf32 = vadd(yi0.qf32, yi1.qf32)  //[0,15]butterfly Im 1,0
              cm4 = #-4                            //set up shuffle for real to complex
           } {
              zr0.sf = zr0.qf32                    //[0,16]normalize qf32 to IEEE Re 0
           } {
              zi0.sf = zi0.qf32                    //[0,17]normaize qf32 to IEEE Im 0
           } {
              yr2.qf32 = vsub(xr0.qf32, xr2.qf32)  //[0,18]butterfly Re 1,2
           } {
              vshuff(zi0, zr0, cm4)                //[0,19]shuffle Re,Im into complex 0
              vmem(buf_o++#1) = zr0.new            //[0,19]save  cx[0]
           } {
              vmem(buf_o++#1) = zi0                //[0,20]save cx[1]
              yi2.qf32 = vsub(xi0.qf32, xi2.qf32)  //[0,20]butterfly Im 1,2
           } {
              yr3.qf32 = vsub(xr1.qf32, xr3.qf32)  //[0,21]butterfly Re 1,2
           } {
              yi3.qf32 = vsub(xi1.qf32, xi3.qf32)  //[0,22]butterfly Im 0,1
           } {
              zi2.qf32 = vsub(yi2.qf32, yr3.qf32)  //[0,24]butterfly Im 1,2
           } {
              zr2.qf32 = vadd(yr2.qf32, yi3.qf32)  //[0,23]butterfly Re 1,2
           } {
              zi2.sf = zi2.qf32                    //[0,26]normalize qf32 to IEEE  2
           } {
              zr2.sf = zr2.qf32                    //[0,25]normalize qf32 to IEEE  2
           } {
              zr1.qf32 = vsub(yr0.qf32, yr1.qf32)  //[0,27]butterfly Re 1,0
              xr0     = vmem(rbuf_i++instep)       //[1, 6]rbuf_i[0]
           } {
              zi1.qf32 = vsub(yi0.qf32, yi1.qf32)  //[0,28]butterfly Im 1,0
              xi0     = vmem(ibuf_i++instep)       //[1, 7]ibuf_i[0]
           } {
              vshuff(zi2, zr2, cm4)                //[0,29]shuffle real and imag into cx n/2
              vmem(bufn_o++#1) = zr2.new           //[0,27]save cx[n/4]
           } {
              zr1.sf = zr1.qf32                    //[0,30]normalize qf32 to IEEE  1
              vmem(bufn_o++#1) = zi2               //[0,29]save cx[n/4 + 1]
           } {
              zi1.sf = zi1.qf32                    //[0,31]normalize qf32 to IEEE  1
           } {
              zi3.qf32 = vadd(yi2.qf32, yr3.qf32)  //[0,32]normalize qf32 to IEEE  3
           } {
              zr3.qf32 = vsub(yr2.qf32, yi3.qf32)  //[0,33]normalize qf32 to IEEE  3
              xr1      = vmem(rbuf_i++instep)      //[1, 8]rbuf_i[n/4]
           } {
              zi3.sf = zi3.qf32                    //[0,34]normalize qf32 to IEEE  3
              xi1      = vmem(ibuf_i++instep)      //[1, 9]ibuf_i[n/4]
           } {
              zr3.sf = zr3.qf32                    //[0,35]normalize qf32 to IEEE  3
           } {
              vshuff(zi1, zr1, cm4)                //[0,36]shuffl real and image into cx n/4
              vmem(buf2n_o++#1) = zr1.new          //[0,36]save cx[n/2]
           } {
              vshuff(zi3, zr3, cm4)                //[0,37]shuffl real and image into cx 3n/4
              vmem(buf3n_o++#1) = zr3.new          //[0,37]save cx[3n/4]
           }:endloop0                              //end i
/* ================================================================================ */
           {  r17:16 = memd(sp+#0)                 //restore r16, r17
              vmem(buf2n_o+#0) = zi1               //[0,38]save cx[n/2 + 1]
              nop
           } {
              r19:18 = memd(sp+#8)                 //restore r18, r19
              vmem(buf3n_o+#0) = zi3               //[0,39]save cx[3n/4 + 1]
           } {
              r21:20 = memd(sp+#16)                //restore r20, r21
              dealloc_return                       //restore stack and return
           }

           .balign 64
.L_size_less_than_256:
           {
              if(p0) jump .L_size_equals_64        //Seperate program execution if n==64
              if(p0) tw_in = add(tw,#384)          //1st stage twiddles stored in 2nd half of the buffer
           }
           {
              xi0 = vmem(ibuf_i++instep)           //[0, 1]imag[i]
              shuf_ctrl2 = #-8                     //setup second shuffle size
              R_3n4 = sub(#128, n3)                //128 - 3*n
              rbuf_o = buf_b                       //[P, 3]setup output real buffer
           } {
              xr1 = vmem(rbuf_i++instep)           //[0, 2]load real[i+n/4]
              ibuf_o = add(buf_b, n4)              //[P, 3]setup output imag buffer
              ni = lsr(n, #7)                      // inner loop count n/128
              dcfetch(mini_tw+#64)                 //prefetch compressed twiddle factors
           } {
              jmax = mux(p2, #7, #8)               //final stages computation
              it = ni;                             //initilize inner loop count
              xi1 = vmem(ibuf_i++instep)           //[0, 3]imag[i+n/4]
              p0 = !cmp.eq(r0,r0)                  //[0,3]disable inner loop control
           }
/* ================================================================================ */
            .balign 64
.L_128_Stage_1:
           {  xr2.cur = vmem(rbuf_i++instep)       //[0,30]real[i+n/2]
              yr0.qf32 = vadd(xr0.qf32, xr2.qf32)  //[0,30]butterfly 0
           } {
              xi2.cur = vmem(ibuf_i++instep)       //[0,31]image[i+n/2]
              yi0.qf32 = vadd(xi0.qf32, xi2.qf32)  //[0,31]butterfly 0
           } {
              xr3.cur = vmem(rbuf_i+#0)            //[0,32]rbuf_i += instep;
              yr1.qf32 = vadd(xr1.qf32, xr3.qf32)  //[0,32]butterfly 1
           } {
              xi3.cur = vmem(ibuf_i+#0)            //[0,33]imag[i+3n/4]
              yi1.qf32 = vadd(xi1.qf32, xi3.qf32)  //[0,33]butterfly 1
           } {
              wr2.tmp = vmem(tw_in++#1)            //[0,34]load real W**2i
              wr2 = vdelta(wr2, vsplat4n)          //[0,34]splat twiddles per stage needs
              pr1.qf32 = vsub(yr0.qf32, yr1.qf32)  //[0,34]bufferfly stage 2, 0
           } {
              wi2.tmp = vmem(tw_in++#1)            //[0,35]load imag W**2i
              wi2 = vdelta(wi2, vsplat4n)          //[0,35]splat twiddles per stage needs
              pi1.qf32 = vsub(yi0.qf32, yi1.qf32)  //[0,35]bufferfly stage 2, 0
           } {
              pr10.qf32 = vmpy(wr2.qf32, pr1.qf32) //[0,36]Re w**2i * Re p1
              yr2.qf32 = vsub(xr0.qf32, xr2.qf32)  //[0,36]butterfly 0
           } {
              pr11.qf32 = vmpy(wi2.qf32, pi1.qf32) //[0,37]Im w**2i * Im p1
              yi2.qf32 = vsub(xi0.qf32, xi2.qf32)  //[0,37]butterfly 0
           } {
              pi10.qf32 = vmpy(wr2.qf32, pi1.qf32) //[0,38]Re w**2i * Im p1
              yr3.qf32 = vsub(xr1.qf32, xr3.qf32)  //[0,38]butterfly 1
           } {
              pi11.qf32 = vmpy(wi2.qf32, pr1.qf32) //[0,39]Im w**2i * Re p1
              yi3.qf32 = vsub(xi1.qf32, xi3.qf32)  //[0,39]butterfly 1
              nop
           } {
              zr1.qf32 = vsub(pr10.qf32,pr11.qf32) //[0,40]bufferfly stage 2, 2
           } {
              zi1.qf32 = vadd(pi10.qf32,pi11.qf32) //[0,41]butterfly stage 2, 2
              wr1.tmp = vmem(tw_in++#1)            //[0,41]load twiddle factor Re W**i
              wr1 = vdelta(wr1, vsplat4n)          //[0,41]splat twiddles per stage needs
           } {
              pi2.qf32 = vsub(yi2.qf32, yr3.qf32)  //[0,42]butterfly stage 2, 1
              wi1.tmp = vmem(tw_in++#1)            //[0,42]load twiddle factor Im W**i
              wi1 = vdelta(wi1, vsplat4n)          //[0,42]splat twiddles per stage needs
           } {
              pr2.qf32 = vadd(yr2.qf32, yi3.qf32)  //[0,43]butterfly stage 2, 1
           } {
              pr3.qf32 = vsub(yr2.qf32, yi3.qf32)  //[0,44]butterfly stage 2, Re 3
              pr21.qf32 = vmpy(wi1.qf32, pi2.qf32) //[0,44]multiply by W**i
           } {
              pr20.qf32 = vmpy(wr1.qf32, pr2.qf32) //[0,45]multiply by W**i
              pi3.qf32 = vadd(yi2.qf32, yr3.qf32)  //[0,45]butterfly stage 2, Im 3
           } {
              pi20.qf32 = vmpy(wr1.qf32, pi2.qf32) //[0,46]multiply by W**i
              zr0.qf32 = vadd(yr0.qf32, yr1.qf32)  //[0,46]0th real output of butterfly
              wr3.tmp = vmem(tw_in++#1)            //[0,46]load butterfly W**3i
              wr3 = vdelta(wr3, vsplat4n)          //[0,46]splat twiddles per stage needs
           } {
              pi21.qf32 = vmpy(wi1.qf32, pr2.qf32) //[0,47]multiply by W**i
              zr2.qf32 = vsub(pr20.qf32, pr21.qf32)//[0,47]output  of 2nd butterfly
              wi3.tmp = vmem(tw_in++#1)            //[0,47]load butterfly W**3i
              wi3 = vdelta(wi3, vsplat4n)          //[0,47]splat twiddles per stage needs
           } {
              pr30.qf32 = vmpy(wr3.qf32, pr3.qf32) //[0,48]spare slot for add/store
              zi0.qf32 = vadd(yi0.qf32, yi1.qf32)  //[0,48]output  of 0th butterfly
              vsplat4n = vmem(df++#1)              //[0,48]read next splat controls
              nop
           } {
              pr31.qf32 = vmpy(wi3.qf32, pi3.qf32) //[0,49]w**3i* pi3
              zi2.qf32 = vadd(pi20.qf32, pi21.qf32)//[0,49]imag[i+n/2]
           } {
              pi30.qf32 = vmpy(wr3.qf32, pi3.qf32) //[0,50]multiply by W**3i
              vshuff(zr2, zr0, shuf_ctrl1)         //[0,50]shuffle xr1, xr0 groups of size j
           } {
              pi31.qf32 = vmpy(wi3.qf32, pr3.qf32) //[0,51]multiply by W**3i
              vshuff(zi2, zi0, shuf_ctrl1)         //[0,51]deal xi1, xi0 across j
           } {
              zr3.qf32 = vsub(pr30.qf32, pr31.qf32)//[0,52]3rd output of 2nd stage butterfly
           } {
              zi3.qf32 = vadd(pi30.qf32, pi31.qf32)//[0,53]3rd output of 2nd stage butterfly
           } {
              tw_in = add(tw, #256)                //[0,54]reset twiddle poiter
              vshuff(zr3, zr1, shuf_ctrl1)         //[0,54]shuffle Re output 3 and 2 blocks of j
           } {
              vshuff(zi3, zi1, shuf_ctrl1)         //[0,55]shuffle Im output 3 and 2 blocks of j
              nop
           } {
              vshuff(zr1, zr0, shuf_ctrl2)         //[0,56]shuffle Re output 1 and 0 blocks j/2
              vmem(rbuf_o++#2) = zr0.new           //[0,56]save rbuf_o[0]
              nop
              nop
           } {
              vshuff(zi1, zi0, shuf_ctrl2)         //[0,57]shuffle Im output 1 and 0 blocks j/2
              vmem(ibuf_o++#2) = zi0.new           //[0,57]save ibuf_o[0]
              nop
              nop
           } {
              vshuff(zr3, zr2, shuf_ctrl2)         //[0,58]shuffle Re output 3 and 2 blocks of j
              vmem(rbuf_o++#-1) = zr2.new          //[0,58]rbuf_o[2]
              nop
              nop
           } {
              vshuff(zi3, zi2, shuf_ctrl2)         //[0,59]shuffle Re output 3 and 2 blocks of j
              vmem(ibuf_o++#-1) = zi2.new          //[0,59]ibuf_o[2]
              nop
           } {
              vmem(rbuf_o++#2) = zr1               //[0,36]save real[i+n/4]
              rbuf_i = buf_b                       //[0,39]re-init Re output buffer
           } {
              vmem(ibuf_o++#2) = zi1               //[0,37] ibuf_o -= outstep;
              ibuf_i = add(buf_b, n4)              //[0,39]re-init Im output buffer
           } {
              vmem(rbuf_o++#1) = zr3               //[0,38]save Real[i+3n/4]
           } {
              vmem(ibuf_o++#1) = zi3               //[0,39]save Imag[i+3n/4]
           } {
              rbuf_o = buf_a                       //[0,39]re-init Re output buffer
              ibuf_o = add(buf_a, n4)              //[0,39]re-init Im output buffer
              xr0 = vmem(rbuf_i++instep)           //[0, 0] load real[i]
           } {
              xi0 = vmem(ibuf_i++instep)           //[0, 1]imag[i]
              shuf_ctrl1=add(shuf_ctrl2,shuf_ctrl2)//[0,43]update 1st shuffle block size
              shuf_ctrl2=add(shuf_ctrl1,shuf_ctrl1)//[0,44]update 2nd shuffle block size		   
           }
/**********************************************************************************************/
           .balign 64
.L_128_Stage_2:
           {
              xr1 = vmem(rbuf_i++instep)           //[0, 2]load real[i+n/4]
           } {
              xi1 = vmem(ibuf_i++instep)           //[0, 3]imag[i+n/4]
           } {  xr2.cur = vmem(rbuf_i++instep)       //[0,30]real[i+n/2]
              yr0.qf32 = vadd(xr0.qf32, xr2.qf32)  //[0,30]butterfly 0
           } {
              xi2.cur = vmem(ibuf_i++instep)       //[0,31]image[i+n/2]
              yi0.qf32 = vadd(xi0.qf32, xi2.qf32)  //[0,31]butterfly 0
           } {
              xr3.cur = vmem(rbuf_i+#0)            //[0,32]rbuf_i += instep;
              yr1.qf32 = vadd(xr1.qf32, xr3.qf32)  //[0,32]butterfly 1
           } {
              xi3.cur = vmem(ibuf_i+#0)            //[0,33]imag[i+3n/4]
              yi1.qf32 = vadd(xi1.qf32, xi3.qf32)  //[0,33]butterfly 1
           } {
              wr2.tmp = vmem(tw_in++#1)            //[0,34]load real W**2i
              wr2 = vdelta(wr2, vsplat4n)          //[0,34]splat twiddles per stage needs
              pr1.qf32 = vsub(yr0.qf32, yr1.qf32)  //[0,34]bufferfly stage 2, 0
           } {
              wi2.tmp = vmem(tw_in++#1)            //[0,35]load imag W**2i
              wi2 = vdelta(wi2, vsplat4n)          //[0,35]splat twiddles per stage needs
              pi1.qf32 = vsub(yi0.qf32, yi1.qf32)  //[0,35]bufferfly stage 2, 0
           } {
              pr10.qf32 = vmpy(wr2.qf32, pr1.qf32) //[0,36]Re w**2i * Re p1
              yr2.qf32 = vsub(xr0.qf32, xr2.qf32)  //[0,36]butterfly 0
           } {
              pr11.qf32 = vmpy(wi2.qf32, pi1.qf32) //[0,37]Im w**2i * Im p1
              yi2.qf32 = vsub(xi0.qf32, xi2.qf32)  //[0,37]butterfly 0
           } {
              pi10.qf32 = vmpy(wr2.qf32, pi1.qf32) //[0,38]Re w**2i * Im p1
              yr3.qf32 = vsub(xr1.qf32, xr3.qf32)  //[0,38]butterfly 1
           } {
              pi11.qf32 = vmpy(wi2.qf32, pr1.qf32) //[0,39]Im w**2i * Re p1
              yi3.qf32 = vsub(xi1.qf32, xi3.qf32)  //[0,39]butterfly 1
              nop
           } {
              zr1.qf32 = vsub(pr10.qf32,pr11.qf32) //[0,40]bufferfly stage 2, 2
           } {
              zi1.qf32 = vadd(pi10.qf32,pi11.qf32) //[0,41]butterfly stage 2, 2
              wr1.tmp = vmem(tw_in++#1)            //[0,41]load twiddle factor Re W**i
              wr1 = vdelta(wr1, vsplat4n)          //[0,41]splat twiddles per stage needs
           } {
              pi2.qf32 = vsub(yi2.qf32, yr3.qf32)  //[0,42]butterfly stage 2, 1
              wi1.tmp = vmem(tw_in++#1)            //[0,42]load twiddle factor Im W**i
              wi1 = vdelta(wi1, vsplat4n)          //[0,42]splat twiddles per stage needs
           } {
              pr2.qf32 = vadd(yr2.qf32, yi3.qf32)  //[0,43]butterfly stage 2, 1
           } {
              pr3.qf32 = vsub(yr2.qf32, yi3.qf32)  //[0,44]butterfly stage 2, Re 3
              pr21.qf32 = vmpy(wi1.qf32, pi2.qf32) //[0,44]multiply by W**i
           } {
              pr20.qf32 = vmpy(wr1.qf32, pr2.qf32) //[0,45]multiply by W**i
              pi3.qf32 = vadd(yi2.qf32, yr3.qf32)  //[0,45]butterfly stage 2, Im 3
           } {
              pi20.qf32 = vmpy(wr1.qf32, pi2.qf32) //[0,46]multiply by W**i
              zr0.qf32 = vadd(yr0.qf32, yr1.qf32)  //[0,46]0th real output of butterfly
              wr3.tmp = vmem(tw_in++#1)            //[0,46]load butterfly W**3i
              wr3 = vdelta(wr3, vsplat4n)          //[0,46]splat twiddles per stage needs
           } {
              pi21.qf32 = vmpy(wi1.qf32, pr2.qf32) //[0,47]multiply by W**i
              zr2.qf32 = vsub(pr20.qf32, pr21.qf32)//[0,47]output  of 2nd butterfly
              wi3.tmp = vmem(tw_in++#1)            //[0,47]load butterfly W**3i
              wi3 = vdelta(wi3, vsplat4n)          //[0,47]splat twiddles per stage needs
           } {
              pr30.qf32 = vmpy(wr3.qf32, pr3.qf32) //[0,48]spare slot for add/store
              zi0.qf32 = vadd(yi0.qf32, yi1.qf32)  //[0,48]output  of 0th butterfly
              vsplat4n = vmem(df++#1)              //[0,48]read next splat controls
              nop
           } {
              pr31.qf32 = vmpy(wi3.qf32, pi3.qf32) //[0,49]w**3i* pi3
              zi2.qf32 = vadd(pi20.qf32, pi21.qf32)//[0,49]imag[i+n/2]
           } {
              pi30.qf32 = vmpy(wr3.qf32, pi3.qf32) //[0,50]multiply by W**3i
              vshuff(zr2, zr0, shuf_ctrl1)         //[0,50]shuffle xr1, xr0 groups of size j
           } {
              pi31.qf32 = vmpy(wi3.qf32, pr3.qf32) //[0,51]multiply by W**3i
              vshuff(zi2, zi0, shuf_ctrl1)         //[0,51]deal xi1, xi0 across j
           } {
              zr3.qf32 = vsub(pr30.qf32, pr31.qf32)//[0,52]3rd output of 2nd stage butterfly
           } {
              zi3.qf32 = vadd(pi30.qf32, pi31.qf32)//[0,53]3rd output of 2nd stage butterfly
           } {
              tw_in = add(tw, #256)                //[0,54]reset twiddle poiter
              vshuff(zr3, zr1, shuf_ctrl1)         //[0,54]shuffle Re output 3 and 2 blocks of j
           } {
              vshuff(zi3, zi1, shuf_ctrl1)         //[0,55]shuffle Im output 3 and 2 blocks of j
              nop
           } {
              vshuff(zr1, zr0, shuf_ctrl2)         //[0,56]shuffle Re output 1 and 0 blocks j/2
              vmem(rbuf_o++#2) = zr0.new           //[0,56]save rbuf_o[0]
              nop
              nop
           } {
              vshuff(zi1, zi0, shuf_ctrl2)         //[0,57]shuffle Im output 1 and 0 blocks j/2
              vmem(ibuf_o++#2) = zi0.new           //[0,57]save ibuf_o[0]
              nop
              nop
           } {
              vshuff(zr3, zr2, shuf_ctrl2)         //[0,58]shuffle Re output 3 and 2 blocks of j
              vmem(rbuf_o++#-1) = zr2.new          //[0,58]rbuf_o[2]
              nop
              nop
           } {
              vshuff(zi3, zi2, shuf_ctrl2)         //[0,59]shuffle Re output 3 and 2 blocks of j
              vmem(ibuf_o++#-1) = zi2.new          //[0,59]ibuf_o[2]
              nop
           } {
              vmem(rbuf_o++#2) = zr1               //[0,36]save real[i+n/4]
              rbuf_i = buf_a                       //[0,39]re-init Re output buffer
           } {
              vmem(ibuf_o++#2) = zi1               //[0,37] ibuf_o -= outstep;
              ibuf_i = add(buf_a, n4)              //[0,39]re-init Im output buffer
           } {
              vmem(rbuf_o++#1) = zr3               //[0,38]save Real[i+3n/4]
           } {
              vmem(ibuf_o++#1) = zi3               //[0,39]save Imag[i+3n/4]
              rbuf_o = buf_b                       //[0,39]re-init Re output buffer
           } {
              xr0 = vmem(rbuf_i++instep)           //[0, 0] load real[i]
              ibuf_o = add(buf_b, n4)              //[0,39]re-init Im output buffer
           }
/*********************************************************************************/
           .balign 64
.L_128_Stage3:
           {
              xi0 = vmem(ibuf_i++instep)           //[0, 1]imag[i]
           } {
              xr1 = vmem(rbuf_i++instep)           //[0, 2]load real[i+n/4]
           } {
              xi1 = vmem(ibuf_i++instep)           //[0, 3]imag[i+n/4]
           } {
              xr2.cur = vmem(rbuf_i++instep)       //[0,30]rbuf_i[n/2]
              yr0.qf32 = vadd(xr0.qf32, xr2.qf32)  //[0,30]butterfly Re 0,0
           } {
              xi2.cur = vmem(ibuf_i++instep)       //[0,31]ibuf_i[n/2]
              yi0.qf32 = vadd(xi0.qf32, xi2.qf32)  //[0,31]butterfly Im 0,0
           } {
              xr3.cur = vmem(rbuf_i+#0)            //[0,32]rbuf_i[3*n/4]
              yr1.qf32 = vadd(xr1.qf32, xr3.qf32)  //[0,32]butterfly Re 0,1
           } {
              xi3.cur = vmem(ibuf_i+#0)            //[0,33]ibuf_i[3*n/4]
              yi1.qf32 = vadd(xi1.qf32, xi3.qf32)  //[0,33]butterfly Im 0,1
           } {
              wr2.tmp = vmem(tw_in++#1)            //[0,34]read Re Wi**2
              wr2 = vdelta(wr2, vsplat4n)          //[0,34]splat twiddles for j=16
              pr1.qf32 = vsub(yr0.qf32, yr1.qf32)  //[0,34]butterfly Re 1,0
           } {
              wi2.tmp = vmem(tw_in++#1)            //[0,35]read Im Wi**2
              wi2 = vdelta(wi2, vsplat4n)          //[0,35]splat twiddles for j=16
              pi1.qf32 = vsub(yi0.qf32, yi1.qf32)  //[0,35]butterfly Im 1,0
           } {
              pr10.qf32 = vmpy(wr2.qf32, pr1.qf32) //[0,36]multply output by Re Wi**2
              yr2.qf32 = vsub(xr0.qf32, xr2.qf32)  //[0,36]butterfly Re 0,2
           } {
              pr11.qf32 = vmpy(wi2.qf32, pi1.qf32) //[0,37]multply output by Im Wi**2
              yi2.qf32 = vsub(xi0.qf32, xi2.qf32)  //[0,37]butterfly Im 0,2
           } {
              pi10.qf32 = vmpy(wr2.qf32, pi1.qf32) //[0,38]multply output by Re Wi**2
              yr3.qf32 = vsub(xr1.qf32, xr3.qf32)  //[0,38]butterfly Re 0,1
           } {
              pi11.qf32 = vmpy(wi2.qf32, pr1.qf32) //[0,39]multply output by Im Wi**2
              yi3.qf32 = vsub(xi1.qf32, xi3.qf32)  //[0,39]butterfly Re 0,3
           } {
              zr1.qf32 = vsub(pr10.qf32, pr11.qf32)//[0,40]butterfly output Re 1
           } {
              zi1.qf32 = vadd(pi10.qf32, pi11.qf32)//[0,41]butterfly output Im 1
              wr1.tmp = vmem(tw_in++#1)            //[0,41]load twiddle Re Wi
              wr1 = vdelta(wr1, vsplat4n)          //[0,41]expand twiddle for 3rd stage
           } {
              pi2.qf32 = vsub(yi2.qf32, yr3.qf32)  //[0,42]butterfly 1, output Im 2
              wi1.tmp = vmem(tw_in++#1)            //[0,42]load twiddle Im Wi
              wi1 = vdelta(wi1, vsplat4n)          //[0,42]expand twiddle for 3rd stage
           } {
              shuf_ctrl1=add(shuf_ctrl2,shuf_ctrl2)//update 1st shuffle
              pr2.qf32 = vadd(yr2.qf32, yi3.qf32)  //[0,43]butterfly 1 output Re 2
           } {
              pr3.qf32 = vsub(yr2.qf32, yi3.qf32)  //[0,44]butterfly 1 output Re 3
              pr21.qf32 = vmpy(wi1.qf32, pi2.qf32) //[0,44]multiply by Im Wi
           } {
              pr20.qf32 = vmpy(wr1.qf32, pr2.qf32) //[0,45]multiply by Re Wi
              pi3.qf32 = vadd(yi2.qf32, yr3.qf32)  //[0,45]butterfly 1 output Im 3
           } {
              pi20.qf32 = vmpy(wr1.qf32, pi2.qf32) //[0,46]multply by Re Wi
              zr0.qf32 = vadd(yr0.qf32, yr1.qf32)  //[0,46]output 0 of butterfly 1
              wr3.tmp = vmem(tw_in++#1)            //[0,46]load Re Wi**3
              wr3 = vdelta(wr3, vsplat4n)          //[0,46]convert to twiddles of stage 3
           } {
              pi21.qf32 = vmpy(wi1.qf32, pr2.qf32) //[0,47]multply by Im Wi
              zr2.qf32 = vsub(pr20.qf32, pr21.qf32)//[0,47]output Re 2 of butterfly 1
              wi3.tmp = vmem(tw_in++#1)            //[0,47]load Im Wi**3
              wi3 = vdelta(wi3, vsplat4n)          //[0,47]convert to twiddles of stage 3
           } {
              pr30.qf32 = vmpy(wr3.qf32, pr3.qf32) //[0,48]multply by Re Wi**3
              zi0.qf32 = vadd(yi0.qf32, yi1.qf32)  //[0,48]output Im 0 of butterfly 1
           } {
              pr31.qf32 = vmpy(wi3.qf32, pi3.qf32) //[0,49]multply by Im Wi**3
              zi2.qf32 = vadd(pi20.qf32, pi21.qf32)//[0,49]output Im 2 of butterfly 1
           } {
              pi30.qf32 = vmpy(wr3.qf32, pi3.qf32) //[0,50]multply by Re Wi**3
              vshuff(zr2, zr0, shuf_ctrl1)         //[0,50]shuff Re output 2, 0 across j=16
              vmem(rbuf_o++#2) = zr0.new           //[0,50]save rbuf_o[0]
           } {
              pi31.qf32 = vmpy(wi3.qf32, pr3.qf32) //[0,51]multply by Im Wi**3
              vshuff(zi2, zi0, shuf_ctrl1)         //[0,51]shuffle Im outputs 2, 0 across j=16
              vmem(ibuf_o++#2) = zi0.new           //[0,51]ibuf_o[0]
              r24=#4
           } {
              vmem(rbuf_o++#-1) = zr2              //[0,54]rbuf_o[2]
              zr3.qf32 = vsub(pr30.qf32, pr31.qf32)//[0,52]output Re 3 of butterfly 1
              loop0(.L_rearrange_output_128_Stage3, r24)
           } {
              vmem(ibuf_o++#-1) = zi2              //[0,55]ibuf_o[2]
              zi3.qf32 = vadd(pi30.qf32, pi31.qf32)//[0,53]output Im 3 of butterfly 1
           } {
              vshuff(zr3, zr1, shuf_ctrl1)         //[0,54]shuffle Outputs Re 3, 1 across j=16
              vmem(rbuf_o++#2) = zr1.new           //[0,60]rbuf_o[1]
              twiddle_step = lsr(n3, #5)           //3*n/128 * 4 hoisted from next block
              rbuf_i = buf_b                       //[0,39]re-init Re output buffer
           } {
              vshuff(zi3, zi1, shuf_ctrl1)         //[0,55]shuffle Outputs Im 3, 1 across j=16
              vmem(ibuf_o++#2) = zi1.new           //[0,61] ibuf_o[1]
           }                                       //end i} end j
           {
              ibuf_i = add(buf_b, n4)              //[0,39]re-init Im output buffer
              vmem(rbuf_o+#0) = zr3                //[0,62] rbuf_o[3] last loop epilog
           } {
              rbuf_o = buf_a                       //[0,39]re-init Re output buffer
              ibuf_o = add(buf_a, n4)              //[0,39]re-init Im output buffer
              vmem(ibuf_o+#0) = zi3                //[0,63] ibuf_o[3] epilog of previous loop
           }
/* ================================================================================ */
           .balign 64
.L_rearrange_output_128_Stage3:
           {
              zr0=vmem(rbuf_i++#1)
           } {
              zr1=vmem(rbuf_i++#1)
              r25 = #-16
           } {
              vdeal(zr1,zr0,r25)
              r25 = #-8
           } {
              vdeal(zr1,zr0,r25)
              r25 = #-64
           } {
              vdeal(zr1,zr0,r25)
              r25 = #-32
           } {
              vdeal(zr1,zr0,r25)
              vmem(rbuf_o++#1)=zr0.new
           } {
              vmem(rbuf_o++#1)=zr1
           }:endloop0
/* ================================================================================ */
            .balign 64
.L_128_last_stage:
           {  ni = lsr(n, #6)                      //loop iterations n/64
              R_n2 = add(n, n)                     //2*n
              ibuf_i = add(buf_a, n4)              //set up imag buf
           } {
              xr0     = vmem(buf_a+#0)             //[0, 4]rbuf_a[0]
              buf_a = add(buf_a, R_n2)             //incrment to rbuf[n/2]
              p3 = sp1loop0(.L_radix_2, ni) //[0,9] for(i=0; i < n/64; i++
           } {
              xi0     = vmem(ibuf_i+#0)            //[0, 5]ibuf_i[0]
              ibuf_i = add(ibuf_i, R_n2)           //increment to ibuf[n/2]
              R_n2 = sub(#128, R_n2)               //set up skip back to next bfly
              instep = R_n2                        //move 2*n into M0
           }
/* ================================================================================ */
            .balign 64
.L_radix_2:
           {  xr1.cur  = vmem(buf_a+#0)            //[0,10]ibuf_i[n/2]
              buf_a = add(buf_a, R_n2)             //increment ibuf to ibuf[1]
              yr0.qf32 = vadd(xr0.qf32, xr1.qf32)  //[0,10]Re 0 of butterfly
           } {
              xi1.cur  = vmem(ibuf_i+#0)           //[0,11]ibuf_i[0]
              ibuf_i = add(ibuf_i, R_n2)           //incrment to ibuf[n/2]
              yi0.qf32 = vadd(xi0.qf32, xi1.qf32)  //[0,11]Im 0 of butterfly
           } {
              if(p3) vmem(buf_b++#1) = yi0_        //[0,12]save cx[1]
              yr0.sf = yr0.qf32                    //[0,12]normalize qf32 to IEEE cx 0
              cm4 = #-4                            //set up shuffle for real,imag -> cx
           } {
              if(p3) vmem(bufn_o++#1) = yi1        //[0,13]save cx[n/2 + 1]
              yi0_.sf = yi0.qf32                   //[0,13]normalize qf32 to IEEE cx 1
           } {
              yr1.qf32 = vsub(xr0.qf32, xr1.qf32)  //[0,14]Re 1 of butterfly
              if(!p3) bufn_o = add(buf_b, n4)      //set up output buffer n/2
              xr0     = vmem(buf_a++instep)        //[1, 4]rbuf_i[0]
           } {
              yi1.qf32 = vsub(xi0.qf32, xi1.qf32)  //[0,15]Im 1 of butterfly
              xi0     = vmem(ibuf_i++instep)       //[1, 5]ibuf_i[0]
           } {
              yr1.sf = yr1.qf32                    //[0,16]normalize qf32 to IEEE cx n/2
           } {
              yi1.sf = yi1.qf32                    //[0,17]normalize qf32 to IEEE cx n/2 + 1
           } {
              vshuff(yi0_, yr0, cm4)               //[0,18]shuffle real and imag -> complex 0
              vmem(buf_b++#1) = yr0.new            //[0,18]save cx[0]
           } {
              vshuff(yi1, yr1, cm4)                //[0,19]shuffle real and imag -> complex n/2
              vmem(bufn_o++#1) = yr1.new           //[0,19]save cx[n/2]
           }:endloop0
           {
              vmem(buf_b+#0) = yi0_                //[1,12]save cx[1]
              ni = lsr(n,#16)
              nop
           } {
              vmem(bufn_o+#0) = yi1                //[0,13]save cx[n/2 + 1]
              jump .L_end_fft
           }
/* ================================================================================ */
           .balign 64
.L_size_equals_64:
           {
              shuf_ctrl1 = #-16
              rbuf_i = add(rbuf_i, #64)
           } {
              xi0 = vmem(ibuf_i++#1)               //[0, 1]imag[i]
              shuf_ctrl2 = #-64                    //setup second shuffle size
              R_3n4 = sub(#128, n3)                //128 - 3*n
              rbuf_o = buf_b                       //[P, 3]setup output real buffer
           } {
              xr1 = vzero                          //[0, 2]load real[i+n/4]
              ibuf_o = add(buf_b, n4)              //[P, 3]setup output imag buffer
              ni = lsr(n, #7)                      //inner loop count n/128
              dcfetch(mini_tw+#64)                 //prefetch compressed twiddle factors
           } {
              jmax = mux(p2, #7, #8)               //final stages computation
              it = ni;                             //initilize inner loop count
              xi1 = vzero                          //[0, 3]imag[i+n/4]
              p0 = !cmp.eq(r0,r0)                  //[0,3]disable inner loop control
           } {
              vdeal(xr1,xr0,shuf_ctrl2)            //xr0,xr1 have 16 values each (corresponding to each leg) and rest zeros.
              xr3 = vzero
           } {
              vdeal(xi1,xi0,shuf_ctrl2)            //xi0,xi1 have 16 values each (corresponding to each leg) and rest zeros.
              xr2 = vmem(rbuf_i++#1)               //[0,30]real[i+n/2]
           }
/* ================================================================================ */
            .balign 64
.L_64_Stage_1:
           {
              vdeal(xr3,xr2,shuf_ctrl2)            //xr2,xr3 have 16 values each (corresponding to each leg) and rest zeros.
              xi2 = vmem(ibuf_i++#1)               //[0,31]image[i+n/2]
              xi3 = vzero
           } {
              vdeal(xi3,xi2,shuf_ctrl2)            //xi2,xi3 have 16 values each (corresponding to each leg) and rest zeros.
           } {
              yi0.qf32 = vadd(xi0.qf32, xi2.qf32)  //[0,15] + [32,47] - Leg 0 + Leg 2
           } {
              yr1.qf32 = vadd(xr1.qf32, xr3.qf32)  //[16,31] + [48,63] - Leg 1 + Leg 3
           } {
              yi1.qf32 = vadd(xi1.qf32, xi3.qf32)  //[16,31] + [48,63] - Leg 1 + Leg 3
           } {
              yr0.qf32 = vadd(xr0.qf32, xr2.qf32)  //[0,15] + [32,47] - Leg 0 + Leg 2
              wr2 = vmem(tw_in++#1)                //[0,34]load real W**2i
           } {
              wi2 = vzero                          //[0,35]load imag W**2i
              pr1.qf32 = vsub(yr0.qf32, yr1.qf32)  //[0,34]bufferfly stage 2, 0
           } {
              vdeal(wi2,wr2,shuf_ctrl2)
           } {
              pi1.qf32 = vsub(yi0.qf32, yi1.qf32)  //[0,35]bufferfly stage 2, 0
           } {
              pr10.qf32 = vmpy(wr2.qf32, pr1.qf32) //[0,36]Re w**2i * Re p1
              yr2.qf32 = vsub(xr0.qf32, xr2.qf32)  //[0,36]butterfly 0
           } {
              pr11.qf32 = vmpy(wi2.qf32, pi1.qf32) //[0,37]Im w**2i * Im p1
              yi2.qf32 = vsub(xi0.qf32, xi2.qf32)  //[0,37]butterfly 0
           } {
              pi10.qf32 = vmpy(wr2.qf32, pi1.qf32) //[0,38]Re w**2i * Im p1
              yr3.qf32 = vsub(xr1.qf32, xr3.qf32)  //[0,38]butterfly 1
           } {
              pi11.qf32 = vmpy(wi2.qf32, pr1.qf32) //[0,39]Im w**2i * Re p1
              yi3.qf32 = vsub(xi1.qf32, xi3.qf32)  //[0,39]butterfly 1
              nop
           } {
              xr2.qf32 = vsub(pr10.qf32,pr11.qf32) //[0,40]bufferfly stage 2, 2
           } {
              xi2.qf32 = vadd(pi10.qf32,pi11.qf32) //[0,41]butterfly stage 2, 2
              wr1 = vmem(tw_in++#1)                //[0,41]load twiddle factor Re W**i
              wi1 = vzero                          //[0,35]load imag W**2i
           } {
              pi2.qf32 = vsub(yi2.qf32, yr3.qf32)  //[0,42]butterfly stage 2, 1
           } {
              vdeal(wi1,wr1,shuf_ctrl2)
           } {
              pr2.qf32 = vadd(yr2.qf32, yi3.qf32)  //[0,43]butterfly stage 2, 1
           } {
              pr3.qf32 = vsub(yr2.qf32, yi3.qf32)  //[0,44]butterfly stage 2, Re 3
              pr21.qf32 = vmpy(wi1.qf32, pi2.qf32) //[0,44]multiply by W**i
           } {
              pr20.qf32 = vmpy(wr1.qf32, pr2.qf32) //[0,45]multiply by W**i
              pi3.qf32 = vadd(yi2.qf32, yr3.qf32)  //[0,45]butterfly stage 2, Im 3
           } {
              pi20.qf32 = vmpy(wr1.qf32, pi2.qf32) //[0,46]multiply by W**i
              xr0.qf32 = vadd(yr0.qf32, yr1.qf32)  //[0,46]0th real output of butterfly
              wr3 = vmem(tw_in++#1)                //[0,46]load butterfly W**3i
           } {
              pi21.qf32 = vmpy(wi1.qf32, pr2.qf32) //[0,47]multiply by W**i
              xr1.qf32 = vsub(pr20.qf32, pr21.qf32)//[0,47]output  of 2nd butterfly
              wi3= vzero
           } {
              vdeal(wi3,wr3,shuf_ctrl2)
           } {
              pr30.qf32 = vmpy(wr3.qf32, pr3.qf32) //[0,48]spare slot for add/store
              xi0.qf32 = vadd(yi0.qf32, yi1.qf32)  //[0,48]output  of 0th butterfly
              nop
           } {
              pr31.qf32 = vmpy(wi3.qf32, pi3.qf32) //[0,49]w**3i* pi3
              xi1.qf32 = vadd(pi20.qf32, pi21.qf32)//[0,49]imag[i+n/2]
           } {
              pi30.qf32 = vmpy(wr3.qf32, pi3.qf32) //[0,50]multiply by W**3i
              xr3.qf32 = vsub(pr30.qf32, pr31.qf32)//[0,52]3rd output of 2nd stage butterfly
           } {
              pi31.qf32 = vmpy(wi3.qf32, pr3.qf32) //[0,51]multiply by W**3i
              rbuf_i = buf_a
              tw_in = tw
           } {
              xi3.qf32 = vadd(pi30.qf32, pi31.qf32)//[0,53]3rd output of 2nd stage butterfly
              ibuf_i = add(buf_a, n4)
              shuf_ctrl1=#-16
           }
/* ================================================================================ */
           .balign 64
.L_rearrange_input_before_Stage_2:
           {
              vshuff(xr1,xr0,shuf_ctrl1)
           } {
              vshuff(xr3,xr2,shuf_ctrl1)
           } {
              vshuff(xi1,xi0,shuf_ctrl1)
           } {
              vshuff(xi3,xi2,shuf_ctrl1)
              shuf_ctrl1=#-32
           } {
              vshuff(xr2,xr0,shuf_ctrl1)
           } {
              vshuff(xr3,xr1,shuf_ctrl1)
           } {
              vshuff(xi2,xi0,shuf_ctrl1)
           } {
              vshuff(xi3,xi1,shuf_ctrl1)
              shuf_ctrl1=#-64
           } {
              vshuff(xr1,xr0,shuf_ctrl1)
           } {
              vshuff(xr3,xr2,shuf_ctrl1)
           } {
              vshuff(xi1,xi0,shuf_ctrl1)
           } {
              vshuff(xi3,xi2,shuf_ctrl1)
           }
/* ================================================================================ */
            .balign 64
.L_64_Stage_2:
           {
              yr0.qf32 = vadd(xr0.qf32, xr2.qf32)  //[0,30]butterfly 0
           } {
              yi0.qf32 = vadd(xi0.qf32, xi2.qf32)  //[0,31]butterfly 0
           } {
              yr1.qf32 = vadd(xr1.qf32, xr3.qf32)  //[0,32]butterfly 1
           } {
              yi1.qf32 = vadd(xi1.qf32, xi3.qf32)  //[0,33]butterfly 1
           } {
              wr2 = vmem(tw_in++#1)                //[0,34]load real W**2i
              pr1.qf32 = vsub(yr0.qf32, yr1.qf32)  //[0,34]bufferfly stage 2, 0
           } {
              wi2 = vzero                          //[0,35]load imag W**2i
           } {
              vdeal(wi2,wr2,shuf_ctrl2)
           } {
              pi1.qf32 = vsub(yi0.qf32, yi1.qf32)  //[0,35]bufferfly stage 2, 0
           } {
              pr10.qf32 = vmpy(wr2.qf32, pr1.qf32) //[0,36]Re w**2i * Re p1
              yr2.qf32 = vsub(xr0.qf32, xr2.qf32)  //[0,36]butterfly 0
           } {
              pr11.qf32 = vmpy(wi2.qf32, pi1.qf32) //[0,37]Im w**2i * Im p1
              yi2.qf32 = vsub(xi0.qf32, xi2.qf32)  //[0,37]butterfly 0
           } {
              pi10.qf32 = vmpy(wr2.qf32, pi1.qf32) //[0,38]Re w**2i * Im p1
              yr3.qf32 = vsub(xr1.qf32, xr3.qf32)  //[0,38]butterfly 1
           } {
              pi11.qf32 = vmpy(wi2.qf32, pr1.qf32) //[0,39]Im w**2i * Re p1
              yi3.qf32 = vsub(xi1.qf32, xi3.qf32)  //[0,39]butterfly 1
              nop
           } {
              pr2.qf32 = vadd(yr2.qf32, yi3.qf32)  //[0,43]butterfly stage 2, 1
           } {
              pr3.qf32 = vsub(yr2.qf32, yi3.qf32)  //[0,44]butterfly stage 2, Re 3
           } {
              xr1.qf32 = vsub(pr10.qf32,pr11.qf32) //[0,40]bufferfly stage 2, 2
           } {
              xi1.qf32 = vadd(pi10.qf32,pi11.qf32) //[0,41]butterfly stage 2, 2
              wr1 = vmem(tw_in++#1)                //[0,41]load twiddle factor Re W**i
           } {
              pi2.qf32 = vsub(yi2.qf32, yr3.qf32)  //[0,42]butterfly stage 2, 1
           } {
              wi1 = vzero                          //[0,35]load imag W**2i
           } {
              vdeal(wi1,wr1,shuf_ctrl2)
           } {
              pr21.qf32 = vmpy(wi1.qf32, pi2.qf32) //[0,44]multiply by W**i
           } {
              pr20.qf32 = vmpy(wr1.qf32, pr2.qf32) //[0,45]multiply by W**i
              pi3.qf32 = vadd(yi2.qf32, yr3.qf32)  //[0,45]butterfly stage 2, Im 3
           } {
              pi20.qf32 = vmpy(wr1.qf32, pi2.qf32) //[0,46]multiply by W**i
              xr0.qf32 = vadd(yr0.qf32, yr1.qf32)  //[0,46]0th real output of butterfly
              wr3 = vmem(tw_in++#1)                //[0,46]load butterfly W**3i
           } {
              pi21.qf32 = vmpy(wi1.qf32, pr2.qf32) //[0,47]multiply by W**i
              xr2.qf32 = vsub(pr20.qf32, pr21.qf32)//[0,47]output  of 2nd butterfly
              wi3= vzero
           } {
              vdeal(wi3,wr3,shuf_ctrl2)
           } {
              pr30.qf32 = vmpy(wr3.qf32, pr3.qf32) //[0,48]spare slot for add/store
              xi0.qf32 = vadd(yi0.qf32, yi1.qf32)  //[0,48]output  of 0th butterfly
              nop
           } {
              pr31.qf32 = vmpy(wi3.qf32, pi3.qf32) //[0,49]w**3i* pi3
              xi2.qf32 = vadd(pi20.qf32, pi21.qf32)//[0,49]imag[i+n/2]
           } {
              pi30.qf32 = vmpy(wr3.qf32, pi3.qf32) //[0,50]multiply by W**3i
           } {
              pi31.qf32 = vmpy(wi3.qf32, pr3.qf32) //[0,51]multiply by W**3i
           } {
              xr3.qf32 = vsub(pr30.qf32, pr31.qf32)//[0,52]3rd output of 2nd stage butterfly
           } {
              xi3.qf32 = vadd(pi30.qf32, pi31.qf32)//[0,53]3rd output of 2nd stage butterfly
           }
/* ================================================================================ */
           .balign 64
.L_rearrange_input_before_Stage_3:
           {
              shuf_ctrl1=#-4
           } {
              vshuff(xr2,xr0,shuf_ctrl1)
           } {
              vshuff(xr3,xr1,shuf_ctrl1)
           } {
              vshuff(xi2,xi0,shuf_ctrl1)
           } {
              vshuff(xi3,xi1,shuf_ctrl1)
              shuf_ctrl1=#-8
           } {
              vshuff(xr1,xr0,shuf_ctrl1)
           } {
              vshuff(xi1,xi0,shuf_ctrl1)
              shuf_ctrl1=#-16
           } {
              vdeal(xr1,xr0,shuf_ctrl1)
           } {
              vdeal(xi1,xi0,shuf_ctrl1)
           } {
              vdeal(xr2,xr0,shuf_ctrl1)
           } {
              vdeal(xi2,xi0,shuf_ctrl1)
           } {
              vdeal(xr3,xr1,shuf_ctrl1)
           } {
              vdeal(xi3,xi1,shuf_ctrl1)
           }
/* ================================================================================ */
            .balign 64
.L_64_Stage_3:
           {
              yr0.qf32 = vadd(xr0.qf32, xr2.qf32)  //[0,30]butterfly 0
           } {
              yi0.qf32 = vadd(xi0.qf32, xi2.qf32)  //[0,31]butterfly 0
           } {
              yr1.qf32 = vadd(xr1.qf32, xr3.qf32)  //[0,32]butterfly 1
           } {
              yi1.qf32 = vadd(xi1.qf32, xi3.qf32)  //[0,33]butterfly 1
           } {
              pr1.qf32 = vsub(yr0.qf32, yr1.qf32)  //[0,34]bufferfly stage 2, 0
           } {
              zr1 = pr1                            //[0,40]bufferfly stage 2, 2
              pi1.qf32 = vsub(yi0.qf32, yi1.qf32)  //[0,35]bufferfly stage 2, 0
           } {
              zi1 = pi1                            //[0,41]butterfly stage 2, 2
              yr2.qf32 = vsub(xr0.qf32, xr2.qf32)  //[0,36]butterfly 0
           } {
              yi2.qf32 = vsub(xi0.qf32, xi2.qf32)  //[0,37]butterfly 0
           } {
              yr3.qf32 = vsub(xr1.qf32, xr3.qf32)  //[0,38]butterfly 1
           } {
              yi3.qf32 = vsub(xi1.qf32, xi3.qf32)  //[0,39]butterfly 1
              nop
           } {
              pi2.qf32 = vsub(yi2.qf32, yr3.qf32)  //[0,42]butterfly stage 2, 1
           } {
              zi2 = pi2                            //[0,49]imag[i+n/2]
              pr2.qf32 = vadd(yr2.qf32, yi3.qf32)  //[0,43]butterfly stage 2, 1
           } {
              zr2 = pr2                            //[0,47]output  of 2nd butterfly
              pr3.qf32 = vsub(yr2.qf32, yi3.qf32)  //[0,44]butterfly stage 2, Re 3
           } {
              zr3 = pr3                            //[0,52]3rd output of 2nd stage butterfly
              pi3.qf32 = vadd(yi2.qf32, yr3.qf32)  //[0,45]butterfly stage 2, Im 3
           } {
              zi3 = pi3 //[0,53]3rd output of 2nd stage butterfly
              zr0.qf32 = vadd(yr0.qf32, yr1.qf32)  //[0,46]0th real output of butterfly
           } {
              zi0.qf32 = vadd(yi0.qf32, yi1.qf32)  //[0,48]output  of 0th butterfly
              shuf_ctrl1=#-64
           }
           //Final rearrangement. Combine two vectors to one.
           {
              vdeal(zr2,zr0,shuf_ctrl1)
           } {
              vdeal(zr3,zr1,shuf_ctrl1)
           } {
              vdeal(zi2,zi0,shuf_ctrl1)
           } {
              vdeal(zi3,zi1,shuf_ctrl1)
              shuf_ctrl1=#-8
           }
           //zr0->y0,y4,y8,y12,...,y3,y7,y11,y15,y16,y20,y4,28,y19,y23,27,31 //Outputs from Leg0 and Leg1 combined
           //zr1->y32,y36,y40,y44,...y35,y39,y43,y47,y48,y52,y56,y60,...y51,y55,y59,y63 //Outputs from Leg2 and Leg3 combined
           {
              vdeal(zr1,zr0,shuf_ctrl1)
           } {
              vdeal(zi1,zi0,shuf_ctrl1)
              shuf_ctrl1=#-4
           } {
              vdeal(zr1,zr0,shuf_ctrl1)
           } {
              vdeal(zi1,zi0,shuf_ctrl1)
              shuf_ctrl1=#-16
           } {
              vshuff(zr1,zr0,shuf_ctrl1)
           } {
              vshuff(zi1,zi0,shuf_ctrl1)
              shuf_ctrl1=#-32
           } {
              vshuff(zr1,zr0,shuf_ctrl1)
           } {
              vshuff(zi1,zi0,shuf_ctrl1)
              shuf_ctrl1=#-4
           }
           //Interleave real and imag parts
           {
              vshuff(zi0,zr0,shuf_ctrl1)
           } {
              vshuff(zi1,zr1,shuf_ctrl1)
           }
           //Store to buffers
           {
              zr0.sf = zr0.qf32
           } {
              zi0.sf = zi0.qf32
              vmem(buf_b++#1) = zr0
           } {
              zr1.sf = zr1.qf32
              vmem(buf_b++#1) = zi0
           } {
              zi1.sf = zi1.qf32
              vmem(buf_b++#1) = zr1
           } {
              vmem(buf_b++#1) = zi1
           }
/* ================================================================================ */
           .balign 64
.L_end_fft:
           {
              r17:16 = memd(sp+#0)                 //restore r17, r16
              r19:18 = memd(sp+#8)                 //restore r19, r18
           } {
              r21:20 = memd(sp+#16)                //restore r21, r20
              r23:22 = memd(sp+#24)                //restore r22, r23
           } {
              r25:24 = memd(sp+#32)                //restore r22, r23
           } {
              dealloc_return
           }

/* ================================================================================ */
       .size  qhdsp_hvx_c1dfft_af_asm_opt, .-qhdsp_hvx_c1dfft_af_asm_opt
/* ================================================================================ */
