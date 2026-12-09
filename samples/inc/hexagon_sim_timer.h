/*
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/* Minimal stub for the simulator-only timer header that
 * qhl/tests/inc/scalar/qhl_common.h pulls in when neither RUN_ON_ADSP
 * nor RUN_ON_ARM is defined.  The ported qhdsp tests do not actually
 * use the measurement helpers; this stub just satisfies the include so
 * the TUs compile. */
#ifndef HEXAGON_SIM_TIMER_H
#define HEXAGON_SIM_TIMER_H
#include <stdint.h>
static inline uint64_t hexagon_sim_read_pcycles(void) { return 0; }
#endif
