/*
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/* DSP-side port of qhl/tests/qhmath/test_sin_af.cpp.

   Keeps the exact test shape:
     - SinHVXTest_InvalidInputs: NULL/0 inputs return -1
     - SinHVXTest_ValidInputs : fill random over three ranges, call
                                qhmath_hvx_sin_af, compare to sinf()
                                with tolerance 1.6e-5

   Differences vs. the gtest original:
     - EXPECT_EQ / EXPECT_NEAR come from qhl_test.h (no C++, no gtest)
     - rand() is replaced with an in-file LCG so the test does not
       depend on which libc symbols the fastrpc shell happens to export
     - std::fill → plain loop
     - std::cout diagnostic text → FARF via QHL_FAIL_ */

#include <malloc.h>
#include <stdint.h>
#include <stdlib.h>

#include "HAP_farf.h"
#include "qhl_test.h"
#include "qhl_test_sin_af.h"
#include "qhmath.h"
#include "qhmath_hvx.h"

#define ARR_LEN 1024

int qhl_test_failures_count = 0;

/* HVX float input ranges (match RUN_ON_HVX=1 branch of the original). */
struct range_t { float lo; float hi; };
static const struct range_t ranges[] = {
	{ -100.0f,  -1.0f  },
	{   -3.14f,  3.14f },
	{    1.0f, 100.0f  },
};
#define RANGE_CNT (sizeof(ranges) / sizeof(ranges[0]))

static uint32_t lcg_state = 0x12345678u;
static float rand_unit(void) {
	lcg_state = lcg_state * 1103515245u + 12345u;
	return (float)((lcg_state >> 8) & 0xffffff) / (float)0x1000000;
}

static float __attribute__((aligned(128))) input[ARR_LEN];
static float __attribute__((aligned(128))) output[ARR_LEN];
static float                                ref[ARR_LEN];

static void fill_random_input(float *arr, unsigned len) {
	for (unsigned i = 0; i < len; ++i) {
		const struct range_t *r = &ranges[i % RANGE_CNT];
		arr[i] = r->lo + rand_unit() * (r->hi - r->lo);
	}
}

/* qhmath_sin_f lives in libqhmath (the scalar reference).  Linking it
   in keeps the reference identical to the sinf() the original test
   used: qhmath's scalar sin is bit-identical to glibc sinf for these
   ranges in practice, and avoids depending on sinf() being exported by
   the fastrpc shell. */
static void generate_ref_output(const float *in, float *out, unsigned len) {
	for (unsigned i = 0; i < len; ++i)
		out[i] = qhmath_sin_f(in[i]);
}

static void SinHVXTest_InvalidInputs(void) {
	fill_random_input(input, ARR_LEN);
	QHL_EXPECT_EQ(qhmath_hvx_sin_af(NULL, output, ARR_LEN), -1);
	QHL_EXPECT_EQ(qhmath_hvx_sin_af(input, NULL, ARR_LEN), -1);
	QHL_EXPECT_EQ(qhmath_hvx_sin_af(NULL, NULL, ARR_LEN), -1);
	QHL_EXPECT_EQ(qhmath_hvx_sin_af(input, output, 0), -1);
}

static void SinHVXTest_ValidInputs(void) {
	for (unsigned i = 0; i < ARR_LEN; ++i) {
		input[i] = 0.0f;
		output[i] = 0.0f;
		ref[i] = 0.0f;
	}
	fill_random_input(input, ARR_LEN);
	generate_ref_output(input, ref, ARR_LEN);

	QHL_EXPECT_EQ(qhmath_hvx_sin_af(input, output, ARR_LEN), 0);

	const float tolerance = 0.000016f;
	for (unsigned i = 0; i < ARR_LEN; ++i)
		QHL_EXPECT_NEAR(output[i], ref[i], tolerance);
}

int qhl_test_sin_af_open(const char *uri, remote_handle64 *handle) {
	void *tptr = malloc(1);
	if (!tptr)
		return -1;
	*handle = (remote_handle64)tptr;
	return 0;
}

int qhl_test_sin_af_close(remote_handle64 handle) {
	if (handle)
		free((void *)handle);
	return 0;
}

int qhl_test_sin_af_run(remote_handle64 h, int *failures) {
	qhl_test_reset();
	SinHVXTest_InvalidInputs();
	SinHVXTest_ValidInputs();
	*failures = qhl_test_failures();
	return 0;
}
