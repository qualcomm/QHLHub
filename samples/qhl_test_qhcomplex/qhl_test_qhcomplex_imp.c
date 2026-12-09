/*
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/* DSP-side dispatcher for the ported qhl/tests/qhcomplex/*.cpp suite.
 *
 * Each ported test file contributes zero or more test functions of
 * signature `void <stem>_<Suite>_<Case>(void)`. port.py emits a
 * tests.inc X-macro file listing every exported function; this TU
 * extern-declares them and exposes them one-at-a-time over fastrpc so
 * the host drives the suite with short RPC calls (long RPCs trip the
 * watchdog). */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "HAP_farf.h"
#include "qhl_test.h"
#include "qhl_test_qhcomplex.h"

int qhl_test_failures_count = 0;

#define X(name) extern void name(void);
#include "tests.inc"
#undef X

struct test_entry {
	const char *name;
	void (*fn)(void);
};

static const struct test_entry all_tests[] = {
#define X(name) { #name, name },
#include "tests.inc"
#undef X
};

#define N_TESTS (int)(sizeof(all_tests) / sizeof(all_tests[0]))

int qhl_test_qhcomplex_open(const char *uri, remote_handle64 *handle) {
	void *tptr = malloc(1);
	if (!tptr)
		return -1;
	*handle = (remote_handle64)tptr;
	return 0;
}

int qhl_test_qhcomplex_close(remote_handle64 handle) {
	if (handle)
		free((void *)handle);
	return 0;
}

int qhl_test_qhcomplex_count(remote_handle64 h, int *n) {
	*n = N_TESTS;
	return 0;
}

int qhl_test_qhcomplex_run_one(remote_handle64 h,
			       int idx,
			       int *failures,
			       char *name_buf,
			       int name_buf_len) {
	if (idx < 0 || idx >= N_TESTS)
		return -1;

	qhl_test_reset();
	all_tests[idx].fn();
	*failures = qhl_test_failures();

	const char *name = all_tests[idx].name;
	int nlen = (int)strlen(name);
	int copy = nlen < name_buf_len - 1 ? nlen : name_buf_len - 1;
	if (copy < 0)
		copy = 0;
	memcpy(name_buf, name, copy);
	if (name_buf_len > 0)
		name_buf[copy] = '\0';

	if (*failures > 0)
		FARF(ERROR, "FAILED %s: %d expect fails", name, *failures);

	return 0;
}
