/*
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/* Hexagon is ILP32.  The aarch64 multiarch copy hard-codes
   __WORDSIZE=64, which truncates uint64_t to 32 bits when compiled for
   Hexagon. */
#define __WORDSIZE            32
#define __WORDSIZE_TIME64_COMPAT32  0
