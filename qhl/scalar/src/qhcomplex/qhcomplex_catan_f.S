/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhcomplex_catan_f.S

@brief
    Computes the complex arctan of z.

    Function prototype

        float complex qhcomplex_catan_f(float complex z)

=============================================================================**/

/*============================================================================*/

.p2align 2
.p2align 4,,15
.global qhcomplex_catan_f
.type qhcomplex_catan_f, @function

/*============================================================================*/

qhcomplex_catan_f:
{
    jump catanf
}
    .size qhcomplex_catan_f, .-qhcomplex_catan_f
