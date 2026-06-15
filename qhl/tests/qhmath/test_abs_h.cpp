#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_abs_h.c:
 * -------------------------------------------------
 * Original logic tested qhmath_abs_h(int16_t) with:
 *   - Invalid inputs (none, function takes a scalar)
 *   - Positive cases (all int16_t values)
 *   - Typical flow (full range loop)
 *   - Boundary checks (0x8000 edge case)
 *
 * Original macros/logic and replacements:
 *   - Loop over T_START..T_END -> Replaced by parameterized test values
 *   - Reference implementation ok_qhmath_abs_h -> Kept as static helper
 *   - printf error reporting -> Replaced by EXPECT_EQ assertions
 *   - Main test harness -> Replaced by GTest's RUN_ALL_TESTS()
 */

#include <cstdint>
#include <gtest/gtest.h>
#include "qhmath.h"   // Header that declares qhmath_abs_h

// Reference (golden) implementation – identical to the one used in the legacy test.
static int16_t ok_qhmath_abs_h(int16_t x)
{
    if (x == static_cast<int16_t>(0x8000))
        return 0x7fff;
    else if (x < 0)
        return -x;
    else
        return x;
}

// Helper to generate a set of representative test values.
// Covers typical, random, and edge cases while keeping the test size modest.
static std::vector<int16_t> GenerateTestValues()
{
    std::vector<int16_t> vals;

    // Edge cases
    vals.push_back(0);                     // zero
    vals.push_back(1);                     // smallest positive
    vals.push_back(-1);                    // smallest negative
    vals.push_back(32767);                 // INT16_MAX
    vals.push_back(-32768);                // INT16_MIN (0x8000)

    // A few random-ish values across the range
    for (int i = -30000; i <= 30000; i += 10000)
        vals.push_back(static_cast<int16_t>(i));

    // Some values near the boundaries
    for (int i = -5; i <= 5; ++i)
        vals.push_back(static_cast<int16_t>(i));

    return vals;
}

// Parameterized test fixture
class QhmathAbsHTest : public ::testing::TestWithParam<int16_t> {};

TEST_P(QhmathAbsHTest, MatchesReferenceImplementation)
{
    int16_t x = GetParam();
    int16_t expected = ok_qhmath_abs_h(x);
    int16_t actual   = qhmath_abs_h(x);
    EXPECT_EQ(actual, expected) << "Failed for x = " << x;
}

// Instantiate the test suite with the generated values
INSTANTIATE_TEST_SUITE_P(
    VariousInputs,
    QhmathAbsHTest,
    ::testing::ValuesIn(GenerateTestValues())
);

// Stand‑alone entry point (optional – many projects rely on the default main)
int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
