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
#include "qhl_test_sin_af.h"
#include "remote.h"
#include "util.h"

static int qhl_test_sin_af_run_host(int domain_id) {
	remote_handle64 handle = -1;
	char *uri = NULL;
	int failures = 0;
	int err;

	err = get_uri(domain_id, qhl_test_sin_af_URI,
		      strlen(qhl_test_sin_af_URI), &uri);
	if (err)
		goto done;

	err = qhl_test_sin_af_open(uri, &handle);
	if (err) {
		printf("open failed: 0x%x\n", err);
		goto done;
	}

	err = qhl_test_sin_af_run(handle, &failures);
	if (err) {
		printf("run failed: 0x%x\n", err);
		goto close;
	}

	if (failures == 0) {
		printf("[  PASSED  ] qhl_test_sin_af\n");
	} else {
		printf("[  FAILED  ] qhl_test_sin_af: %d expectation(s)\n",
		       failures);
		printf("  (enable FARF ERROR logging on the DSP to see "
		       "per-failure detail)\n");
		err = (int)failures;
	}

close:
	qhl_test_sin_af_close(handle);
done:
	free(uri);
	return err;
}

int main(int argc, char *argv[]) {
	int opt, domain_id = CDSP_DOMAIN_ID;

	while ((opt = getopt(argc, argv, "d:")) != -1) {
		switch (opt) {
		case 'd':
			domain_id = atoi(optarg);
			break;
		default:
			printf("Usage: qhl_test_sin_af_test [-d domain]\n");
			return -1;
		}
	}

	printf("qhl_test_sin_af on %s\n", get_domain_name(domain_id));
	int err = check_and_enable_unsigned_module_loading(domain_id);
	if (err)
		return err;

	return qhl_test_sin_af_run_host(domain_id);
}
