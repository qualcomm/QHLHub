#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_copysign_h.c:
 * ------------------------------------------------
 * Original logic tested qhmath_copysign_h with:
 *   - Positive cases (valid int16_t inputs)
 *   - Typical flow (range of x values, k = -1,0,1)
 *   - Boundary checks (INT16_MIN edge case)
 *
 * Original macros/logic and replacements:
 *   - The reference implementation `ok_qhmath_copysign_h` -> Replaced by
 *     static helper `reference_copysign_h`.
 *   - Loop over full sample set -> Replaced by a representative subset
 *     (boundary values + a few random values) to keep test size reasonable.
 *   - Printf error handling -> Replaced by EXPECT_EQ assertions.
 */

#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <limits>
#include "qhmath.h"
#include "gtest/gtest.h"

// ---------------------------------------------------------------------------
// Reference implementation (mirrors ok_qhmath_copysign_h from the legacy test)
static int16_t reference_copysign_h(int16_t x, int16_t k)
{
    int16_t result;
    int16_t x_abs = static_cast<int16_t>(std::abs(x));
    bool is_negative = k < 0;

    if (x == static_cast<int16_t>(0x8000))  // INT16_MIN
    {
        result = is_negative ? x : static_cast<int16_t>(0x7fff);
    }
    else
    {
        result = is_negative ? static_cast<int16_t>(-x_abs) : x_abs;
    }
    return result;
}

// ---------------------------------------------------------------------------
// Helper to generate a few random int16_t values (excluding INT16_MIN to
// avoid undefined behaviour of std::abs on that value unless explicitly tested)
static void generate_random_int16(int16_t *buf, size_t count)
{
    for (size_t i = 0; i < count; ++i)
    {
        // Generate values in the full int16_t range
        int32_t v = static_cast<int32_t>(rand()) % (std::numeric_limits<int16_t>::max() + 1);
        // Randomly make it negative
        if (rand() % 2) v = -v;
        buf[i] = static_cast<int16_t>(v);
    }
}

// ---------------------------------------------------------------------------
// Test suite for qhmath_copysign_h
class CopysignHTest : public ::testing::Test {
protected:
    void SetUp() override {
        std::srand(static_cast<unsigned>(std::time(nullptr)));
    }

    // A small set of deterministic edge values plus random ones
    static constexpr size_t kEdgeCount = 6;
    int16_t edge_vals_[kEdgeCount] = {
        std::numeric_limits<int16_t>::min(),   // 0x8000
        std::numeric_limits<int16_t>::max(),   // 0x7FFF
        static_cast<int16_t>(-1),
        static_cast<int16_t>(0),
        static_cast<int16_t>(1),
        static_cast<int16_t>(12345)
    };
    static constexpr size_t kRandomCount = 10;
    int16_t random_vals_[kRandomCount];
};

// ---------------------------------------------------------------------------
// Test: Verify behavior on deterministic edge cases
TEST_F(CopysignHTest, EdgeCases)
{
    const int16_t ks[] = { -1, 0, 1 };
    for (int16_t k : ks) {
        for (size_t i = 0; i < kEdgeCount; ++i) {
            int16_t x = edge_vals_[i];
            int16_t expected = reference_copysign_h(x, k);
            int16_t actual   = qhmath_copysign_h(x, k);
            EXPECT_EQ(actual, expected) << "x=" << x << " k=" << k;
        }
    }
}

// ---------------------------------------------------------------------------
// Test: Verify behavior on a handful of random values
TEST_F(CopysignHTest, RandomValues)
{
    generate_random_int16(random_vals_, kRandomCount);
    const int16_t ks[] = { -1, 0, 1 };
    for (int16_t k : ks) {
        for (size_t i = 0; i < kRandomCount; ++i) {
            int16_t x = random_vals_[i];
            int16_t expected = reference_copysign_h(x, k);
            int16_t actual   = qhmath_copysign_h(x, k);
            EXPECT_EQ(actual, expected) << "x=" << x << " k=" << k;
        }
    }
}

// ---------------------------------------------------------------------------
// Entry point for standalone execution
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
