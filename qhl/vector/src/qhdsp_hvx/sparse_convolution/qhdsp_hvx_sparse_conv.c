/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_sparse_conv_ah.c

@brief
    Calculates sparse convulution for input indexes with  mask_sizeXmask_size kernel.

    Function prototype
    int32_t qhdsp_hvx_sparse_conv_scatter_ah(uint16_t *restrict input_idxs, uint32_t input_idxs_sz,
                                             int16_t *restrict input_vals, uint32_t width, uint32_t height,
                                             int16_t *restrict mask, int32_t mask_size, void *scratchpad,
                                             uint32_t scratchpad_sz)

    int32_t qhdsp_hvx_sparse_conv_gather_ah(uint16_t *restrict  input_idxs, uint32_t input_idxs_sz,
                                            uint32_t width, int32_t  mask_size, int32_t *restrict output_vals,
                                            void *scratchpad, uint32_t scratchpad_sz)

=============================================================================**/

#include <stddef.h>
#include "hvx_internal.h"

typedef union
{
    HVX_VectorPair VV;
    struct
    {
       HVX_Vector l;
       HVX_Vector h;
    } V;
} HVX_VP;


int32_t qhdsp_hvx_sparse_conv_scatter_ah(
    uint16_t *restrict  input_idxs,
    uint32_t            input_idxs_sz,
    int16_t  *restrict  input_vals,
    uint32_t            width,
    uint32_t            height,
    int16_t *restrict   mask,
    int32_t             mask_size,
    void                *scratchpad,
    uint32_t            scratchpad_sz)
{
    if((input_idxs == NULL) || (input_idxs_sz == 0) || (input_vals == NULL) ||
       (width == 0) || (height == 0) || (mask == NULL) || (mask_size == 0) ||
       (scratchpad == NULL) || (scratchpad_sz == 0))
    {
        return -1;
    }

    HVX_Vector Vx, Vnewx, Vnewy;
    HVX_Vector Voffsetx, Voffsety;
    HVX_Vector Vwidth;
    HVX_Vector Vdisplacement;

    HVX_Vector sline1p, sline1c;
    HVX_Vector VkernelVals;
    HVX_Vector zero, minus_one;

    HVX_VectorPred Vpred;

    HVX_VP VPnewxPair;
    HVX_VP VPres, VPscatterOffset;

    HVX_Vector *iptr1;

    int i,j,k;
    int16_t *kernel_address;
    int32_t anchor, input_val;
    int vectors_in_rounddown;
    int leftover = mask_size;
    int32_t leftover_size;
    int32_t scatter_addr;
    uint32_t last_valid;
    int16_t offsety;

    anchor = mask_size/2 + 1;

    Vwidth = Q6_Vh_vsplat_R(width);
    Vdisplacement = Q6_Vh_vsplat_R(anchor);

    zero = Q6_V_vzero();
    minus_one = Q6_Vh_vsplat_R(-1);

    Vpred = Q6_Q_vcmp_eq_VbVb(Q6_Vh_vsplat_R(0x0001), Q6_Vh_vsplat_R(0xFF01));
    Voffsetx = Q6_Vh_prefixsum_Q(Vpred);

    vectors_in_rounddown = mask_size/64;
    leftover = mask_size & 63;
    leftover_size = leftover * sizeof(uint16_t);
    scatter_addr = (int32_t)((int8_t*)scratchpad + 128); // keep first vector for gather
    last_valid = scratchpad_sz - 128 - 1;

    for(i = 0; i < input_idxs_sz; i++)
    {
        Q6_dcfetch_A(input_idxs + 2*(i+32));
        Q6_dcfetch_A(input_idxs + 2*(i+32));
        Q6_dcfetch_A(input_vals + i + 32);
        Vx = Q6_Vh_vsplat_R(input_idxs[2*i]);
        input_val = input_vals[i];

        kernel_address = mask;
        for(j = -anchor+1; j < anchor; j++)
        {
            offsety = input_idxs[2*i+1]+j;
            if(offsety < 0 || offsety >= height)
            {
                kernel_address += mask_size;
                continue;
            }
            Voffsety = Q6_Vh_vsplat_R(offsety);
            iptr1 = (HVX_Vector*)kernel_address;
            sline1p = *iptr1++;
            for(k = 0; k < vectors_in_rounddown; k++)
            {
                Vnewy = Voffsety;
                Vnewx = Q6_Vh_vadd_VhVh(Vx, Voffsetx);

                Vnewx = Q6_Vh_vsub_VhVh(Vnewx, Vdisplacement);
                Vnewx = Q6_Vh_vadd_VhVh(Vnewx, Q6_Vh_vsplat_R(64*k));

                /*Check for border conditions*/
                Vpred = Q6_Q_vcmp_gt_VhVh(Vwidth, Vnewx);
                Vnewx = Q6_V_vmux_QVV(Vpred, Vnewx, minus_one);
                Vnewy = Q6_V_vmux_QVV(Vpred, Vnewy, minus_one);

                Vpred = Q6_Q_vcmp_gt_VhVh(Vnewx, minus_one);
                Vnewx = Q6_V_vmux_QVV(Vpred, Vnewx, minus_one);
                Vnewy = Q6_V_vmux_QVV(Vpred, Vnewy, minus_one);

                /* Offsets for scatter table*/
                VPscatterOffset.VV = Q6_Ww_vmpy_VhVh(Vwidth, Vnewy);
                VPnewxPair.VV = Q6_Ww_vsxt_Vh(Vnewx);
                VPscatterOffset.V.l = Q6_Vw_vadd_VwVw(VPscatterOffset.V.l, VPnewxPair.V.l);
                VPscatterOffset.V.h = Q6_Vw_vadd_VwVw(VPscatterOffset.V.h, VPnewxPair.V.h);

                /* kernel values*/
                sline1c = *iptr1++;
                VkernelVals = Q6_V_valign_VVR(sline1c, sline1p, (uint32_t)kernel_address);
                sline1p = sline1c;
                kernel_address += 64;

                /* multiply kernel line by input*/
                VPres.VV= Q6_Ww_vmpy_VhRh(VkernelVals, Q6_P_vsplath_R(input_val));

                /* Write result to memory*/
                VPscatterOffset.V.l = Q6_Vw_vasl_VwR(VPscatterOffset.V.l, 2);
                Q6_vscatteracc_RMVwV(scatter_addr, last_valid, VPscatterOffset.V.l, VPres.V.l);

                VPscatterOffset.V.h = Q6_Vw_vasl_VwR(VPscatterOffset.V.h, 2);
                Q6_vscatteracc_RMVwV(scatter_addr, last_valid, VPscatterOffset.V.h, VPres.V.h);

            }
            if(leftover > 0)
            {
                Vnewy = Voffsety;
                Vnewx = Q6_Vh_vadd_VhVh(Vx, Voffsetx);

                Vnewx = Q6_Vh_vsub_VhVh(Vnewx, Vdisplacement);
                Vnewx = Q6_Vh_vadd_VhVh(Vnewx, Q6_Vh_vsplat_R(64*vectors_in_rounddown));

                /*Check for border conditions*/
                Vpred = Q6_Q_vcmp_gt_VhVh(Vwidth, Vnewx);
                Vnewx = Q6_V_vmux_QVV(Vpred, Vnewx, minus_one);
                Vnewy = Q6_V_vmux_QVV(Vpred, Vnewy, minus_one);

                Vpred = Q6_Q_vcmp_gt_VhVh(Vnewx, minus_one);
                Vnewx = Q6_V_vmux_QVV(Vpred, Vnewx, minus_one);
                Vnewy = Q6_V_vmux_QVV(Vpred, Vnewy, minus_one);

                /* Offsets for scatter table*/
                VPscatterOffset.VV = Q6_Ww_vmpy_VhVh(Vwidth, Vnewy);
                VPnewxPair.VV = Q6_Ww_vsxt_Vh(Vnewx);
                VPscatterOffset.V.l = Q6_Vw_vadd_VwVw(VPscatterOffset.V.l, VPnewxPair.V.l);
                VPscatterOffset.V.h = Q6_Vw_vadd_VwVw(VPscatterOffset.V.h, VPnewxPair.V.h);

                /* kernel values*/
                sline1c = *iptr1++;
                VkernelVals = Q6_V_valign_VVR(sline1c, sline1p, (uint32_t)kernel_address);
                VkernelVals = Q6_V_valign_VVR(VkernelVals, zero, leftover_size);
                VkernelVals = Q6_V_vror_VR(VkernelVals, 128-leftover_size);
                kernel_address += leftover;

                /* multiply kernel line by input*/
                VPres.VV= Q6_Ww_vmpy_VhRh(VkernelVals, Q6_P_vsplath_R(input_val));

                /* Write result to memory*/
                VPscatterOffset.V.l = Q6_Vw_vasl_VwR(VPscatterOffset.V.l, 2);
                Q6_vscatteracc_RMVwV(scatter_addr, last_valid, VPscatterOffset.V.l, VPres.V.l);

                VPscatterOffset.V.h = Q6_Vw_vasl_VwR(VPscatterOffset.V.h, 2);
                Q6_vscatteracc_RMVwV(scatter_addr, last_valid, VPscatterOffset.V.h, VPres.V.h);
            }
        }
    }

    return 0;
}


int32_t qhdsp_hvx_sparse_conv_gather_ah(
    uint16_t *restrict  input_idxs,
    uint32_t            input_idxs_sz,
    uint32_t            width,
    int32_t             mask_size,
    int32_t  *restrict  output_vals,
    void                *scratchpad,
    uint32_t            scratchpad_sz)
{
    if((input_idxs == NULL) || (input_idxs_sz == 0) || (width == 0) ||
       (output_vals == NULL) || (scratchpad == NULL) || (scratchpad_sz == 0))
    {
        return -1;
    }

    HVX_Vector *iptr1, *Vres;

    HVX_Vector Vindices;
    HVX_VP VPindicesPair;
    HVX_Vector Vwidth;

    int i;
    int vectors_in_rounddown;
    int leftover = mask_size;
    int32_t scatter_addr;
    uint32_t last_valid;
    int32_t leftover_size;

    scatter_addr = (int32_t)((int8_t*)scratchpad + 128); // keep first vector for gather
    last_valid = scratchpad_sz - 128 - 1;

    vectors_in_rounddown = (input_idxs_sz*2) / 64;
    leftover = (input_idxs_sz*2) & 63;
    leftover_size = leftover * sizeof(uint16_t);
    iptr1 = (HVX_Vector*)input_idxs;
    Vres = (HVX_Vector*)scratchpad;
    Vwidth = Q6_V_vsplat_R((width << 16) + 1);

    for(i = 0; i < vectors_in_rounddown; i++) {
        Vindices = *iptr1++;

        VPindicesPair.VV = Q6_Ww_vmpy_VhVh(Vindices, Vwidth);

        Vindices = Q6_Vw_vadd_VwVw(VPindicesPair.V.l, VPindicesPair.V.h);
        Vindices = Q6_Vw_vasl_VwR(Vindices, 2);
        Q6_vgather_ARMVw(Vres, scatter_addr, last_valid, Vindices);

        vmem(output_vals) = *Vres;
        output_vals += 32;
    }
    if(leftover > 0) {
        Vindices = Q6_V_valign_VVR(*iptr1, Q6_Vh_vsplat_R(-1), leftover_size);
        Vindices = Q6_V_vror_VR(Vindices, (128-leftover_size));

        VPindicesPair.VV = Q6_Ww_vmpy_VhVh(Vindices, Vwidth);

        Vindices = Q6_Vw_vadd_VwVw(VPindicesPair.V.l, VPindicesPair.V.h);
        Vindices = Q6_Vw_vasl_VwR(Vindices, 2);
        Q6_vgather_ARMVw(Vres, scatter_addr, last_valid, Vindices);

        vstu_variable(output_vals, leftover_size, *Vres);
    }
    return 0;
}

int32_t qhdsp_hvx_sparse_conv_ah(
    uint16_t *restrict  input_idxs,
    uint32_t            input_idxs_sz,
    int16_t  *restrict  input_vals,
    uint32_t            width,
    uint32_t            height,
    int16_t *restrict   mask,
    int32_t             mask_size,
    int32_t  *restrict  output_vals,
    void                *scratchpad,
    uint32_t            scratchpad_sz)
{
    qhdsp_hvx_sparse_conv_scatter_ah( input_idxs, input_idxs_sz, input_vals, width, height, mask, mask_size, scratchpad, scratchpad_sz);
    qhdsp_hvx_sparse_conv_gather_ah( input_idxs, input_idxs_sz, width, mask_size, output_vals, scratchpad, scratchpad_sz);
    return 0;
}
