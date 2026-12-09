/*
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/* Picolibc stubs for the fastrpc skel environment.
 *
 * Picolibc expects _Geterrno (TLS errno accessor) and __heap_start /
 * __heap_end (linker-script heap bounds) to be provided by a startup
 * file / linker script.  The fastrpc shared-object model has neither,
 * so we supply minimal replacements here.
 *
 * A 256 KB BSS heap is enough for picolibc's malloc to satisfy anything
 * these math tests do (they allocate on-DSP via rpcmem, not malloc).
 */
#include <stdint.h>

static int _qhl_errno;

int *_Geterrno(void *rr) {
    (void)rr;
    return &_qhl_errno;
}

static uint8_t _qhl_heap[256 * 1024] __attribute__((aligned(16)));

/* Weak so a real linker-script definition (if one ever shows up) wins. */
__attribute__((weak)) uint8_t *__heap_start = _qhl_heap;
__attribute__((weak)) uint8_t *__heap_end   = _qhl_heap + sizeof(_qhl_heap);
