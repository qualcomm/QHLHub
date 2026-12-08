/*
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
#include <errno.h>
#include <getopt.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "AEEStdErr.h"
#include "qhl_smoke.h"
#include "remote.h"
#include "rpcmem.h"
#include "util.h"

#define N 64

static int qhl_smoke_run(int domain_id) {
	remote_handle64 handle = -1;
	float *in = NULL, *out = NULL;
	char *uri = NULL;
	int err, max_err_ulp = 0;

	in  = (float *)rpcmem_alloc(RPCMEM_HEAP_ID_SYSTEM,
				    RPCMEM_DEFAULT_FLAGS, N * sizeof(float));
	out = (float *)rpcmem_alloc(RPCMEM_HEAP_ID_SYSTEM,
				    RPCMEM_DEFAULT_FLAGS, N * sizeof(float));
	if (!in || !out) {
		err = -ENOMEM;
		goto done;
	}

	for (int i = 0; i < N; i++)
		in[i] = (float)(i - N / 2) * (3.14159265358979f / (float)(N / 2));

	err = get_uri(domain_id, qhl_smoke_URI, strlen(qhl_smoke_URI), &uri);
	if (err)
		goto done;

	err = qhl_smoke_open(uri, &handle);
	if (err) {
		printf("open failed: 0x%x\n", err);
		goto done;
	}

	err = qhl_smoke_sin_af(handle, in, N, out, N);
	if (err) {
		printf("sin_af failed: 0x%x\n", err);
		goto close;
	}

	printf("qhmath_hvx_sin_af on %d samples:\n", N);
	for (int i = 0; i < N; i += 8) {
		printf("  in=% .4f  out=% .6f  ref=% .6f  dx=% .2e\n",
		       in[i], out[i], sinf(in[i]), out[i] - sinf(in[i]));
		float diff = fabsf(out[i] - sinf(in[i]));
		if (diff > 1e-3f)
			max_err_ulp++;
	}
	if (max_err_ulp)
		printf("FAIL: %d samples exceed 1e-3 tolerance\n", max_err_ulp);
	else
		printf("PASS\n");

close:
	qhl_smoke_close(handle);
done:
	free(uri);
	if (in)  rpcmem_free(in);
	if (out) rpcmem_free(out);
	return err;
}

int main(int argc, char *argv[]) {
	int opt, domain_id = CDSP_DOMAIN_ID, err;

	while ((opt = getopt(argc, argv, "d:")) != -1) {
		switch (opt) {
		case 'd':
			domain_id = atoi(optarg);
			break;
		default:
			printf("Usage: qhl_smoke_test [-d domain]\n");
			return -1;
		}
	}
	if (domain_id == -1)
		domain_id = CDSP_DOMAIN_ID;

	printf("qhl_smoke on %s\n", get_domain_name(domain_id));
	err = check_and_enable_unsigned_module_loading(domain_id);
	if (err)
		return err;

	return qhl_smoke_run(domain_id);
}
