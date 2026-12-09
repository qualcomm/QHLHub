/*
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/* Shim for Hexagon: the real aarch64 bits/math-vector.h pulls in
   __SVFloat32_t and __aarch64_vector_pcs__, neither of which exists on
   the Hexagon target.  We still need the empty __DECL_SIMD_* macros
   that mathcalls.h expects; libm-simd-decl-stubs.h provides them. */
#ifndef _MATH_H
# error "Never include <bits/math-vector.h> directly; include <math.h> instead."
#endif

#include <bits/libm-simd-decl-stubs.h>
