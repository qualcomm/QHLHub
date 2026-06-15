#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_sigmoid_h.c
 * -----------------------------------------------------------------------------
 * Original logic tested qhmath_sigmoid_h(x) with:
 *   • Positive cases (valid 16-bit fixed‑point inputs covering the full range)
 *   • Typical flow (mapping int16_t domain to a float range of [−8, +8])
 *   • Accuracy checks (elementwise, plus max/avg error stats vs. floating‑point reference)
 *
 * Macro → Wrapper mapping:
 *   • gen_ok_test()                 → TestSigmoidH::SetUp() fills input & reference arrays
 *   • Manual loops                  → TEST_F cases (AccuracyFullRange)
 *   • Error calculations            → EXPECT_NEAR per element + EXPECT_LE for max error
 *
 * APIs under test (from qhmath.h):
 *   int16_t qhmath_sigmoid_h(int16_t x);        // returns Q15 fixed‑point
 *   float   qhmath_sigmoid_f(float x);          // floating‑point reference
 *
 * Fixed‑point format alignment:
 *   • Q15 maps 1.0 → 32767 (not 32768). The reference mapping saturates & rounds to Q15
 *     before comparison to avoid systematic +1 LSB bias near the top end.
 *
 * Tolerances & rationale:
 *   • Elementwise tolerance: ≤ 2 LSB (accounts for rounding & saturation order across full domain).
 *   • Max error bound: ≤ 2 LSB; average error is logged for information only.
 *
 * Logging:
 *   • Reports MAX/AVG error in both fixed‑point and float units.
 */
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <vector>
#include <iostream>
#include "gtest/gtest.h"
#include "qhmath.h"

#ifndef N_SAMPLES
#define N_SAMPLES (1 << 16) // Full range of int16_t inputs
#endif
#ifndef Q15_SCALE_F
#define Q15_SCALE_F 32767.0f // Q15 scale: 1.0 -> 32767
#endif

class TestSigmoidH : public ::testing::Test {
protected:
  std::vector<int16_t> input_;
  std::vector<int16_t> output_;
  std::vector<int16_t> expect_;

  static inline int16_t saturate_q15_from_float(float v) {
    if (v <= 0.0f) return 0;
    if (v >= 1.0f) return 32767;
    const int32_t q = static_cast<int32_t>(std::lrintf(v * Q15_SCALE_F));
    return static_cast<int16_t>(q <= 0 ? 0 : (q >= 32767 ? 32767 : q));
  }

  void SetUp() override {
    input_.resize(N_SAMPLES);
    output_.resize(N_SAMPLES);
    expect_.resize(N_SAMPLES);
    for (uint32_t i = 0; i < N_SAMPLES; ++i) {
      int16_t x_i = static_cast<int16_t>(i);
      // Map raw int16_t domain to [-8, +8] (Q3.12 style): x_f = (x_i / 32768.0f) * 8.0f
      float x_f = static_cast<float>(x_i) / 32768.0f;
      x_f *= 8.0f;
      float ref_f = qhmath_sigmoid_f(x_f);
      int16_t ref_q15 = saturate_q15_from_float(ref_f);
      input_[i]  = x_i;
      expect_[i] = ref_q15;
    }
  }

  void RunSigmoid() {
    for (uint32_t i = 0; i < N_SAMPLES; ++i) {
      output_[i] = qhmath_sigmoid_h(input_[i]);
    }
  }

  void ComputeErrors(int16_t &max_err, float &avg_err) const {
    int64_t sum_err = 0;
    max_err = 0;
    for (uint32_t i = 0; i < N_SAMPLES; ++i) {
      int16_t err = static_cast<int16_t>(std::abs(output_[i] - expect_[i]));
      sum_err += err;
      if (err > max_err) max_err = err;
    }
    avg_err = static_cast<float>(sum_err) / static_cast<float>(N_SAMPLES);
  }
};

TEST_F(TestSigmoidH, AccuracyFullRange) {
  RunSigmoid();
  // Element-wise comparison – allow tolerance of 2 LSB
  for (uint32_t i = 0; i < N_SAMPLES; ++i) {
    EXPECT_NEAR(static_cast<float>(output_[i]),
                static_cast<float>(expect_[i]),
                2.0f) << "Mismatch at index " << i;
  }

  // Error statistics
  int16_t max_err = 0;
  float avg_err = 0.0f;
  ComputeErrors(max_err, avg_err);

  float max_err_f = static_cast<float>(max_err) / Q15_SCALE_F;
  float avg_err_f = avg_err / Q15_SCALE_F;

  EXPECT_LE(max_err, 2) << "Maximum error exceeds 2 LSB (" << max_err_f << " in float)";
  std::cout << "MAX error: " << max_err << " [fixed-point] = " << max_err_f << " [float]\n";
  std::cout << "AVG error: " << avg_err << " [fixed-point] = " << avg_err_f << " [float]\n";
}

int main(int argc, char **argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
