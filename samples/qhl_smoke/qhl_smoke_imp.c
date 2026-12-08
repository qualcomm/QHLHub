/*
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
#include <malloc.h>
#include <stdint.h>
#include <stdlib.h>

#include "HAP_farf.h"
#include "qhl_smoke.h"
#include "qhmath_hvx.h"

int qhl_smoke_open(const char *uri, remote_handle64 *handle) {
	void *tptr = malloc(1);

	if (!tptr)
		return -1;

	*handle = (remote_handle64)tptr;
	return 0;
}

int qhl_smoke_close(remote_handle64 handle) {
	if (handle)
		free((void *)handle);
	return 0;
}

/* qhmath_hvx_sin_af requires VLEN(128)-byte aligned buffers.  The
   fastrpc pool returns 8-byte-aligned memory, so we memcpy into an
   aligned scratch and back. */
int qhl_smoke_sin_af(remote_handle64 h,
		     const float *input, int inputLen,
		     float *output, int outputLen)
{
	float *aligned_in, *aligned_out;
	int ret;

	if (inputLen != outputLen || inputLen <= 0)
		return -1;

	aligned_in  = (float *)memalign(128, inputLen * sizeof(float));
	aligned_out = (float *)memalign(128, outputLen * sizeof(float));
	if (!aligned_in || !aligned_out) {
		free(aligned_in);
		free(aligned_out);
		return -1;
	}

	for (int i = 0; i < inputLen; i++)
		aligned_in[i] = input[i];

	ret = qhmath_hvx_sin_af(aligned_in, aligned_out, (uint32_t)inputLen);

	for (int i = 0; i < outputLen; i++)
		output[i] = aligned_out[i];

	free(aligned_in);
	free(aligned_out);
	return ret;
}
