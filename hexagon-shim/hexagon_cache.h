/*
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/* Minimal replica of the Hexagon SDK's hexagon_cache.h.
   The real header lives in the Hexagon Tools sysroot; upstream LLVM
   does not ship it.  Only the prototypes are needed by QHL sources -
   the symbols themselves are resolved by the fastrpc shell at load
   time. */
#ifndef HEXAGON_CACHE_H
#define HEXAGON_CACHE_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void hexagon_buffer_clean(const uint8_t *addr, size_t nbytes);
void hexagon_buffer_cleaninv(const uint8_t *addr, size_t nbytes);
void hexagon_buffer_inv(const uint8_t *addr, size_t nbytes);

void q6_buffer_clean(const uint8_t *addr, size_t nbytes);
void q6_buffer_cleaninv(const uint8_t *addr, size_t nbytes);
void q6_buffer_inv(const uint8_t *addr, size_t nbytes);

#ifdef __cplusplus
}
#endif

#endif
