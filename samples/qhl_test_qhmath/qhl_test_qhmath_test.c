/*
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
#include <errno.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "AEEStdErr.h"
#include "qhl_test_qhmath.h"
#include "remote.h"
#include "util.h"

static int run_on_domain(int domain_id, int verbose) {
	remote_handle64 handle = -1;
	char *uri = NULL;
	int err, n = 0;
	int tests_passed = 0, tests_failed = 0, total_expect_fail = 0;

	/* Several ValidInputs tests allocate ~16 KB of float arrays on the
	 * stack. The fastrpc default DSP thread stack is small enough that
	 * this trips the stack guard. Raise it before the first handle open. */
	struct remote_rpc_thread_params tp = {
		.domain = domain_id,
		.prio = -1,
		.stack_size = 256 * 1024,
	};
	(void)remote_session_control(FASTRPC_THREAD_PARAMS, &tp, sizeof(tp));

	err = get_uri(domain_id, qhl_test_qhmath_URI,
		      strlen(qhl_test_qhmath_URI), &uri);
	if (err)
		goto done;

	err = qhl_test_qhmath_open(uri, &handle);
	if (err) {
		printf("open failed: 0x%x\n", err);
		goto done;
	}

	err = qhl_test_qhmath_count(handle, &n);
	if (err) {
		printf("count failed: 0x%x\n", err);
		goto close;
	}
	printf("[==========] %d test cases\n", n);

	for (int i = 0; i < n; i++) {
		char name[256] = {0};
		int failures = 0;

		err = qhl_test_qhmath_run_one(handle, i, &failures,
					      name, sizeof(name));
		if (err) {
			printf("[  CRASH   ] test %d: RPC err 0x%x\n", i, err);
			tests_failed++;
			/* The PD is torn down after a DSP-side fault.
			   Reopen so we can continue past the crash. */
			qhl_test_qhmath_close(handle);
			handle = -1;
			if (qhl_test_qhmath_open(uri, &handle)) {
				printf("reopen after crash failed\n");
				goto done;
			}
			continue;
		}
		if (failures == 0) {
			tests_passed++;
			if (verbose)
				printf("[  PASSED  ] %s\n", name);
		} else {
			tests_failed++;
			total_expect_fail += failures;
			printf("[  FAILED  ] %s (%d expect fails)\n",
			       name, failures);
		}
	}

	printf("[==========] %d passed, %d failed (%d total expect fails)\n",
	       tests_passed, tests_failed, total_expect_fail);
	err = tests_failed ? tests_failed : 0;

close:
	qhl_test_qhmath_close(handle);
done:
	free(uri);
	return err;
}

int main(int argc, char *argv[]) {
	int opt, domain_id = CDSP_DOMAIN_ID, verbose = 0;

	while ((opt = getopt(argc, argv, "d:v")) != -1) {
		switch (opt) {
		case 'd':
			domain_id = atoi(optarg);
			break;
		case 'v':
			verbose = 1;
			break;
		default:
			printf("Usage: qhl_test_qhmath_test [-d domain] [-v]\n");
			return -1;
		}
	}

	printf("qhl_test_qhmath on %s\n", get_domain_name(domain_id));
	int err = check_and_enable_unsigned_module_loading(domain_id);
	if (err)
		return err;

	return run_on_domain(domain_id, verbose);
}
