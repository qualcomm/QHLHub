/** ====================================================================
* Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
* SPDX-License-Identifier: BSD-3-Clause-Clear

/* ==================================================================== */
/*                                                                      */
/*                       QUALCOMM INC                                   */
/*                                                                      */
/*                       Copyright (c) 2022                             */
/*                       All Rights Reserved                            */
/*                                                                      */
/* ==================================================================== */
/* ==================================================================== */
/* Description                                                          */
/* ============                                                         */
/* Takes a complex spectrum in frequency domain and converts it to the  */
/* real spectrum. The original data is real and placed in the real and  */
/* imaginary locations of the input complex time domain signal.         */
/* Real frequency is 2n points, but only n+1 need to be copmputed, the  */
/* remaining n-1 values are simply X(N-k)*, time reversed & conjugated. */
/*                                                                      */
/* Math function                                                        */
/* =============                                                        */
/*  o G[k]   =  (X(k)   + X*(N-k))/2 - jW  .(X(k)   - X*(N-k))/2        */
/*  o G[N-k] =  (X(N-k) + X*(k)  )/2 + jW* .(X(N-k) - X*(k)  )/2        */
/*                                                                      */
/* C Model                                                              */
/* =============                                                        */
#if 0
void fft_cx2r(float *Xk, float *w2, float *Gk, int n)
{
     int k;
     float fn, fxr, fxi, bxr, bxi, fw2r, fw2i, bw2r, bw2i;
     float sr, si, dr, di, yr, yi;

        fxr = Xk[0];
        fxi = Xk[1];
        Gk[0] = 2.f*(fxr + fxi);
        Gk[1] = 0.f;
        Gk[2*n  ] = 2.f*(fxr - fxi);
        Gk[2*n+1] = 0.f;

        for(k=1; k < n/2; k++)
        {
                fw2r = w2[k    ];
                fw2i = w2[n/2-k];

                fxr = Xk[2*k];
                fxi = Xk[2*k+1];

                bxr = Xk[2*(n-k)];
                bxi = Xk[2*(n-k)+1];

                sr = fxr + bxr;
                di = fxi - bxi;
                dr = bxr - fxr;
                si = fxi + bxi;

                yr = si * fw2r - dr * fw2i;
                yi = si * fw2i + dr * fw2r;

                Gk[2*k      ] = sr + yr;
                Gk[2*k+1    ] = yi + di;

                Gk[2*(n-k)  ] = sr - yr;
                Gk[2*(n-k)+1] = yi - di;
        }
        fxr = Xk[2*(n/2)];
        fxi = Xk[2*(n/2)+1];
        Gk[2*(n/2)  ] = 2.f*fxr;
        Gk[2*(n/2)+1] =-2.f*fxi;
        return;
}
#endif
/*   Implementation                                                     */
/*   ==============                                                     */
/*      Code is converted into a butterfly due to symmetry, twiddles    */
/*      optimized just to use a cos table size n/2. Final divide by 2   */
/*      is avoided and assumed absorbed into subsequent functions.      */
/*      From the math function definition the equation can be converted */
/*      into a butterfly with all values reused to halve compute.       */
/*      The twiddle table is also optimized as 0 to PI/2 the sine is    */
/*      time reversed sequence so saving 50% memory.                    */
/* Performance                                                          */
/* ===========                                                          */
/*                                                                      */
/*    For Real Data Sequence of 2n values                               */
/*       packets = 2.5n + 10     n = 128  cycles = 330                  */
/*                                                                      */
/*    Data use                                                          */
/*       text       384bytes                                            */
/*       stack      48bytes                                             */
/*       tables     2*n  bytes                                          */
/*                                                                      */
/* ==================================================================== */
               .text
               .p2align 4
               .global fft_cx2r_asm
               .type   fft_cx2r_asm, @function
/* ==================================================================== */
#define  Xk        r0      //input complex frequency domain
#define  w2        r1      //twiddle factors for correction to real
#define  Gk        r2      //output real frequency domain 0-n (n+1 to 2n-1 symmetric)
#define  n         r3      //size of input complex frequency
/* ==================================================================== */
#define  wN2       r28     //cos(n-k) = sin k
#define  XNk       r4      //reverse orer complex spectrum pointer
#define  GNk       r5      //reverse orer real spectrum pointer
#define  fxi_fxr   r7:6    //forwards complex spectrum values
#define  fxi       r7      //imag
#define  fxr       r6      //real
#define  bxi_bxr   r9:8    //backwards complex spectrum values
#define  bxi       r9      //imag
#define  bxr       r8      //real
#define  fw2r      r10     //cos(PI.k/N)
#define  fw2i      r11     //-sin(PI.k/N)
#define  dr        r12     //input butterfly values
#define  di        r13     //input butterfly values
#define  sr        r14     //input butterfly values
#define  si        r15     //input butterfly values
#define  yr        r16     //rotated si,dr
#define  yi        r17     //rotated si,dr
#define  sr_       r18     //copy of sr
#define  di_       r19     //copy of di
#define  z0i_z0r   r21:20  //low output
#define  z0i       r21     //imag
#define  z0r       r20     //real
#define  z1i_z1r   r23:22  //high output
#define  z1i       r23     //aimag
#define  z1r       r22     //real
#define  n_org     r25
#define  Gk_1      r27
#define  Gk_1_conj r26
/* ==================================================================== */
fft_cx2r_asm:
       {
     	  allocframe(#48)              //[P, 0]reserve 48bytes of stack
	   } {
		  memd(sp+#0) = r17:16         //[P, 1]save r16,r17
		  memd(sp+#8) = r19:18         //[P, 1]save r18,r19
	   } {
	      memd(sp+#16) = r21:20        //[P, 2]save r20, r21
		  memd(sp+#24) = r23:22        //[P, 3]save r23,r22	   
	   } {
	      memd(sp+#32) = r25:24
	      memd(sp+#40) = r27:26        //Save r27,r26	    
	   } {
          XNk = addasl(Xk, n, #3)      //[P, 0]set up X[2*n]
          fxi_fxr = memd(Xk++#1<<3)    //[P, 0]fxr=Xk[2*k]; fxi=Xk[2*k+1];
          n_org = add(n, #-1)
       } {
          GNk = addasl(Gk, n, #3)      //[P, 1]setup G[2*n] real freq. ptr
          wN2 = addasl(w2, n, #1)      //[P, 1]cos(PI/2-i) = sin(i)
       } {
          sr = sfadd(fxr, fxi)         //[P, 2]compute G[0]/G[N]
          dr = sfsub(fxr, fxi)         //[P, 2]compute G[0]/G[N]
          XNk = add(XNk, #-8)          //[P, 2]setup ptr X[N]
       } {
		  r24 = ##0x3F000000           //[ constant 0.5
		  Gk_1 = add(Gk, #8)
		  Gk_1_conj = addasl(Gk, n, #4)
       } {
		  n = lsr(n, #1)               //[P, 3]adjust loop count n/2
          fxi_fxr = memd(Xk++#1<<3)    //[P, 3]fxr=Xk[2*k]; fxi=Xk[2*k+1];
          w2 = add(w2, #4)             //[P, 3]starting k = 1
       } {
          z1r = sfadd(dr, dr)          //[P, 4]compute G[N] = X0r - X0i
          z0r = sfadd(sr, sr)          //[P, 4]compute G[0] = X0r + X0i
          z1i = #0                     //[P, 4]imag values 0 at 0,N
          z0i = #0                     //[P, 4]imag values 0 at 0,N
       } {
          n = add(n, #-2)              //[P, 5]correct for 0,N values
          wN2 = add(wN2, #-4)          //[P, 5]set ptr W[1]
          bxi_bxr = memd(XNk++#-1<<3)  //[P, 5]bxr = Xk[2*(N-1)]; bxi = Xk[2*(N-1)+1];
          nop
       }
	   {
	      z0i = sfmpy(z0i, r24)
		  z0r = sfmpy(z0r, r24)
	   }
	   {
	      z1i = sfmpy(z1i, r24)
		  z1r = sfmpy(z1r, r24)
	   } {
          memd(Gk++#1<<3) = z0i_z0r    //[P, 6]save G[0]
          memd(GNk++#-1<<3) = z1i_z1r  //[P, 6]save G[N]
          nop
          nop
       } {
          fw2r = memw(w2++#1<<2)       //[0, 1]load W[1].r
          fw2i = memw(wN2++#-1<<2)     //[0, 1]load W[1].i
          dr = sfsub(bxr, fxr)         //[0, 1]x(n-k).r - x(k).r
          si = sfadd(fxi, bxi)         //[0, 1]x(n-k).i + x(k).i
       }  {
          di = sfsub(fxi, bxi)         //[0, 2]x(k).i - x(n-k).r
          sr = sfadd(fxr, bxr)         //[0, 2]x(n-k).r + x(k).r
          nop
          nop
       } {
          fxi_fxr = memd(Xk++#1<<3)    //[0, 3]fxr=Xk[2*k]; fxi=Xk[2*k+1];
          bxi_bxr = memd(XNk++#-1<<3)  //[0, 3]bxr = Xk[2*(n-k)]; bxi = Xk[2*(n-k)+1];
          loop0(.L_rfft_loop, n)       //[P, 8]set up loopm run n-1 times
          p0 = cmp.eq(n,#0)
       } {
          yr = sfmpy(si, fw2r)         //[0, 4]si*w.r
          yi = sfmpy(dr, fw2r)         //[0, 4]dr*w.r
          sr_ = sr                     //[0, 4]copy sr for pipeline
          nop
       } {
          yr += sfmpy(dr, fw2i)        //[0, 5]si*w.r+dr*w.i
          yi -= sfmpy(si, fw2i)        //[0, 5]dr*w.r-si*w.i
          di_ = di                     //[0, 5]copy di for pipeline
          if(p0) jump .L_last_steps
       }
/* ==================================================================== */
         .balign 64
.L_rfft_loop:
       {  fw2r = memw(w2++#1<<2)       //[0, 1]load W[k].r
          fw2i = memw(wN2++#-1<<2)     //[0, 1]load W[k].i
          dr = sfsub(bxr, fxr)         //[1, 0]x(n-k).r - x(k).r
          si = sfadd(fxi, bxi)         //[1, 0]x(n-k).i + x(k).i
       } {
          di = sfsub(fxi, bxi)         //[1, 1]x(k).i - x(n-k).r
          sr = sfadd(fxr, bxr)         //[1, 1]x(n-k).r + x(k).r
       } {
          z0r = sfadd(sr_, yr)         //[0, 8]sr + yr
          z0i = sfadd(yi, di_)         //[0, 8]di + yi
          fxi_fxr = memd(Xk++#1<<3)    //[1, 2]fxr=Xk[2*k]; fxi=Xk[2*k+1];
       } {
          z1r = sfsub(sr_, yr)         //[0, 9]sr - yr
          z1i = sfsub(yi, di_)         //[0, 9]yi + di
          bxi_bxr = memd(XNk++#-1<<3)  //[1, 3]bxr = Xk[2*(n-k)]; bxi = Xk[2*(n-k)+1];
       } {
	      z0i = sfmpy(z0i, r24)
		  z0r = sfmpy(z0r, r24)
	   } {
	      z1i = sfmpy(z1i, r24)
		  z1r = sfmpy(z1r, r24)
	   } {
          memd(Gk++#1<<3) = z0i_z0r    //[0,10][2*k] = sr + yr; Gk[2*k+1    ] = yi+di;
          yr = sfmpy(si, fw2r)         //[1, 5]si*w.r
          yi = sfmpy(dr, fw2r)         //[1, 5]dr*w.r
          sr_ = sr                     //[1, 4]copy sr for pipeline
       } {
          memd(GNk++#-1<<3) = z1i_z1r  //[0,11][2*(n-k)]=sr-yr; Gk[2*(n-k)+1] = yi-di;
          yr += sfmpy(dr, fw2i)        //[1, 4]si*w.r+dr*w.i
          yi -= sfmpy(si, fw2i)        //[1, 4]dr*w.r-si*w.i
          di_ = di                     //[1, 5]copy di for pipeline
       }:endloop0
/* ==================================================================== */
.falign
.L_last_steps:
       {  fxr = sfadd(fxr, fxr)        //[E, 0]compute G[n/2]
       } {
          fxi = togglebit(fxi, #31)    //[E, 1]conjugate x[N/2]
		  fxr = sfmpy(fxr, r24)
       } {
          z0r = sfadd(sr, yr)          //[1, 8]sr + yr
          z0i = sfadd(yi, di)          //[1, 8]di + yi
       } {
          z1r = sfsub(sr, yr)          //[1, 9]sr - yr
          z1i = sfsub(yi, di)          //[1, 9]yi + di
       } {
	      z0i = sfmpy(z0i, r24)
		  z0r = sfmpy(z0r, r24)
	   } {
	      z1i = sfmpy(z1i, r24)
		  z1r = sfmpy(z1r, r24)
	   } {
          memd(Gk++#1<<3) = z0i_z0r    //[1,10][2*k] = sr + yr; Gk[2*k+1    ] = yi+di;
          fxi = sfadd(fxi, fxi)        //[E, 4]compute G[N/2]
       } {
          memd(GNk++#-1<<3) = z1i_z1r  //[1,11][2*(n-k)]=sr-yr; Gk[2*(n-k)+1] = yi-di;
          fxi = sfmpy(fxi, r24)
       }
	   {
          memd(Gk+#0<<3) = fxi_fxr     //[E, 6]G[N/2] = X[n/2]*
		  loop0(.L_remaining_conjugate, n_org)       //[P, 8]set up loop to calculate remaining (N/2-1) elements
		  Gk_1_conj = add(Gk_1_conj, #-8)
       }
/* ==========================================================================*/
.falign
.L_remaining_conjugate:
	   {
	       r21:20 = memd(Gk_1++#1<<3)
	   } {
		   r21 = togglebit(r21, #31)
	   } {
      	   memd(Gk_1_conj++#-1<<3) = r21:20
	   }:endloop0
/* ===========================================================================*/
	   {
          r17:16=memd(sp+#0)           //[E, 3]restore r16,17
          r19:18=memd(sp+#8)           //[E, 5]restore r18,19
	   } {
          r21:20=memd(sp+#16)          //[E, 6]restore r20,21
          r23:22 = memd(sp+#24)        //[E, 7]restore r22,23
	   } {
		  r25:24 = memd(sp+#32)
		  r27:26 = memd(sp+#40)
        }
		{
		  dealloc_return               //[E, 7]return to caller
        }
.size    fft_cx2r_asm, .-fft_cx2r_asm
