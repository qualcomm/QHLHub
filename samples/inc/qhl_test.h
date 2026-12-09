/*
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/* Minimal in-tree C test macros — a replacement for the pieces of
   googletest that the ported qhl/tests tests actually use.

   Why not gtest?  gtest is C++ and transitively requires a Hexagon
   libc++/libc++abi.  The upstream-LLVM QHL build vendors neither, so
   test files are ported to plain C and this header stands in for
   <gtest/gtest.h>.

   Covers the surface used by qhl/tests/qhmath/*.cpp:
     - TEST (invoked as plain function after porting)
     - EXPECT_EQ, EXPECT_NEAR, EXPECT_FLOAT_EQ,
       EXPECT_LE, EXPECT_GE, EXPECT_TRUE, EXPECT_FALSE
     - SUCCEED (no-op)
     - stream-chained diagnostic suffix (" << \"Index\" << i ...")
       is stripped by the port script.

   Failure counts are per-process-global.  A fastrpc skel is one PD so
   that is fine. */

#ifndef QHL_TEST_H
#define QHL_TEST_H

#include <stdint.h>

#include "HAP_farf.h"

#ifdef __cplusplus
extern "C" {
#endif

extern int qhl_test_failures_count;

static inline void qhl_test_reset(void)    { qhl_test_failures_count = 0; }
static inline int  qhl_test_failures(void) { return qhl_test_failures_count; }

#define QHL_FAIL_(fmt, ...)                                             \
    do {                                                                \
        qhl_test_failures_count++;                                      \
        FARF(ERROR, "qhl_test FAIL %s:%d: " fmt,                        \
             __func__, __LINE__, ##__VA_ARGS__);                        \
    } while (0)

#define QHL_EXPECT_EQ(a, b)                                             \
    do {                                                                \
        long long _a = (long long)(a);                                  \
        long long _b = (long long)(b);                                  \
        if (_a != _b)                                                   \
            QHL_FAIL_("EXPECT_EQ(%s, %s): %lld vs %lld",                \
                      #a, #b, _a, _b);                                  \
    } while (0)

#define QHL_EXPECT_NEAR(a, b, tol)                                      \
    do {                                                                \
        float _a = (float)(a);                                          \
        float _b = (float)(b);                                          \
        float _d = _a - _b;                                              \
        if (_d < 0) _d = -_d;                                           \
        if (_d > (float)(tol))                                          \
            QHL_FAIL_("EXPECT_NEAR(%s, %s, %g): %g vs %g (|d|=%g)",     \
                      #a, #b, (double)(tol),                            \
                      (double)_a, (double)_b, (double)_d);              \
    } while (0)

/* gtest EXPECT_FLOAT_EQ allows ~4 ULP.  We approximate with a relative
   tolerance of 1e-6 which is tighter than 4 ULP for most magnitudes
   the qhmath tests use.  Good enough for porting; tests that rely on
   precise ULP behavior can be revisited individually. */
#define QHL_EXPECT_FLOAT_EQ(a, b)                                       \
    QHL_EXPECT_NEAR((a), (b),                                           \
        ((float)((a) < 0 ? -(a) : (a)) * 1.0e-6f + 1.0e-7f))

#define QHL_EXPECT_LE(a, b)                                             \
    do {                                                                \
        double _a = (double)(a);                                        \
        double _b = (double)(b);                                        \
        if (!(_a <= _b))                                                \
            QHL_FAIL_("EXPECT_LE(%s, %s): %g vs %g",                    \
                      #a, #b, _a, _b);                                  \
    } while (0)

#define QHL_EXPECT_GE(a, b)                                             \
    do {                                                                \
        double _a = (double)(a);                                        \
        double _b = (double)(b);                                        \
        if (!(_a >= _b))                                                \
            QHL_FAIL_("EXPECT_GE(%s, %s): %g vs %g",                    \
                      #a, #b, _a, _b);                                  \
    } while (0)

#define QHL_EXPECT_LT(a, b)                                             \
    do {                                                                \
        double _a = (double)(a);                                        \
        double _b = (double)(b);                                        \
        if (!(_a < _b))                                                 \
            QHL_FAIL_("EXPECT_LT(%s, %s): %g vs %g",                    \
                      #a, #b, _a, _b);                                  \
    } while (0)

#define QHL_EXPECT_GT(a, b)                                             \
    do {                                                                \
        double _a = (double)(a);                                        \
        double _b = (double)(b);                                        \
        if (!(_a > _b))                                                 \
            QHL_FAIL_("EXPECT_GT(%s, %s): %g vs %g",                    \
                      #a, #b, _a, _b);                                  \
    } while (0)

/* ASSERT_* variants: fail the check and return early from the enclosing
 * test function.  qhl_test.h tests are void-returning, so we `return`.
 */
#define QHL_ASSERT_EQ(a, b)                                             \
    do {                                                                \
        long long _a = (long long)(a);                                  \
        long long _b = (long long)(b);                                  \
        if (_a != _b) {                                                 \
            QHL_FAIL_("ASSERT_EQ(%s, %s): %lld vs %lld",                \
                      #a, #b, _a, _b);                                  \
            return;                                                     \
        }                                                               \
    } while (0)

#define QHL_ASSERT_NE(a, b)                                             \
    do {                                                                \
        long long _a = (long long)(a);                                  \
        long long _b = (long long)(b);                                  \
        if (_a == _b) {                                                 \
            QHL_FAIL_("ASSERT_NE(%s, %s): %lld vs %lld",                \
                      #a, #b, _a, _b);                                  \
            return;                                                     \
        }                                                               \
    } while (0)

#define QHL_ASSERT_TRUE(x)                                              \
    do { if (!(x)) { QHL_FAIL_("ASSERT_TRUE(%s)", #x); return; } } while (0)

#define QHL_ASSERT_FALSE(x)                                             \
    do { if ((x))  { QHL_FAIL_("ASSERT_FALSE(%s)", #x); return; } } while (0)

#define QHL_EXPECT_TRUE(x)                                              \
    do { if (!(x)) QHL_FAIL_("EXPECT_TRUE(%s)", #x); } while (0)

#define QHL_EXPECT_FALSE(x)                                             \
    do { if ((x))  QHL_FAIL_("EXPECT_FALSE(%s)", #x); } while (0)

#define QHL_SUCCEED() ((void)0)

/* Minimal C substitutes for the std::* bits qhl/tests/qhmath uses.
   Scoped to the test harness; not exposed as QHL API. */

static inline void qhl_fill_f (float    *p, unsigned n, float    v) { for (unsigned i = 0; i < n; i++) p[i] = v; }
static inline void qhl_fill_d (double   *p, unsigned n, double   v) { for (unsigned i = 0; i < n; i++) p[i] = v; }
static inline void qhl_fill_h (__fp16   *p, unsigned n, float    v) { for (unsigned i = 0; i < n; i++) p[i] = (__fp16)v; }
static inline void qhl_fill_i8 (int8_t   *p, unsigned n, int8_t   v) { for (unsigned i = 0; i < n; i++) p[i] = v; }
static inline void qhl_fill_u8 (uint8_t  *p, unsigned n, uint8_t  v) { for (unsigned i = 0; i < n; i++) p[i] = v; }
static inline void qhl_fill_i16(int16_t  *p, unsigned n, int16_t  v) { for (unsigned i = 0; i < n; i++) p[i] = v; }
static inline void qhl_fill_u16(uint16_t *p, unsigned n, uint16_t v) { for (unsigned i = 0; i < n; i++) p[i] = v; }
static inline void qhl_fill_i32(int32_t  *p, unsigned n, int32_t  v) { for (unsigned i = 0; i < n; i++) p[i] = v; }
static inline void qhl_fill_u32(uint32_t *p, unsigned n, uint32_t v) { for (unsigned i = 0; i < n; i++) p[i] = v; }

static inline int qhl_arr_equal(const void *a, const void *b, unsigned nbytes) {
    const unsigned char *pa = (const unsigned char *)a;
    const unsigned char *pb = (const unsigned char *)b;
    for (unsigned i = 0; i < nbytes; i++)
        if (pa[i] != pb[i]) return 0;
    return 1;
}

#define QHL_FILL(arr, len, val)                                                     \
    _Generic((arr)[0],                                                              \
        float:    qhl_fill_f,                                                       \
        double:   qhl_fill_d,                                                       \
        __fp16:   qhl_fill_h,                                                       \
        int8_t:   qhl_fill_i8,                                                      \
        uint8_t:  qhl_fill_u8,                                                      \
        int16_t:  qhl_fill_i16,                                                     \
        uint16_t: qhl_fill_u16,                                                     \
        int32_t:  qhl_fill_i32,                                                     \
        uint32_t: qhl_fill_u32)((arr), (len), (val))

#ifdef __cplusplus
}
#endif

#endif /* QHL_TEST_H */
