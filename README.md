# QHL HUB

**QHL HUB** is a consolidated repository for the Qualcomm Hexagon DSPs (v68 and above), combining both scalar libraries and vector libraries. It provides a comprehensive set of functions for mathematical computations, linear algebra, and digital signal processing, leveraging scalar instructions and HVX intrinsics to maximize performance and accuracy. Floating‑point vector libraries are supported on v68 and above.

Performance and accuracy are critical to every mathematical operation. Accordingly, most kernel sources are written in C and assembly language, while testcases are implemented using the gtest framework to ensure robust validation.

The QHL HUB libraries are organized into the following groups:

- **Scalar Math / Vector Math**
Common mathematical computations on real numbers, complex numbers, or vectors of fixed‑point and floating‑point data.

- **Scalar Complex / Vector Complex**
Mathematical computations on complex numbers.

- **Scalar BLAS / Vector BLAS**
Basic linear algebra operations on scalars and vectors.

- **Scalar DSP / Vector DSP**
Digital signal processing operations on scalars and vectors of fixed‑point or floating‑point data.

## List of Kernels in Qualcomm Hexagon Library

This section provides a comprehensive list of kernels supported in the Qualcomm Hexagon Library (QHL), covering both scalar and HVX implementations where available.


<details>
<summary><strong>Click to expand full kernel list</strong></summary>

<br>

|                          | LIST OF KERNELS IN QUALCOMM HEXAGON LIBRARY   |                                 |
|:-----------------------------------|:----------------------------------------------|:------------------------------------------|
|                                 |                                            |                                        |
| **Test Name**                          | **Scalar API Name**                               | **Vector API Name**                           |
| qhl_2d_fft_real_af                    | None                         | qhdsp_hvx_r2dfft_af                          |
| qhl_2d_fft_real_ah                    | None                         | qhdsp_hvx_acw_r2dfft_aub                     |
| qhl_2d_fft_real_ahf                   | None                         | qhdsp_hvx_r2dfft_ahf                         |
| qhl_ab_convert_aqf16                  | None                         | qhmath_hvx_ab_convert_aqf16                  |
| qhl_ab_convert_aqf32                  | None                         | qhmath_hvx_ab_convert_aqf32                  |
| qhl_abs_af                            | qhmath_abs_af                | None                                         |
| qhl_abs_ah                            | qhmath_abs_ah                | None                                         |
| qhl_abs_f                             | qhmath_abs_f                 | None                                         |
| qhl_abs_h                             | qhmath_abs_h                 | None                                         |
| qhl_acos_af                           | qhmath_acos_af               | qhmath_hvx_acos_af                           |
| qhl_acos_ah                           | None                         | qhmath_hvx_acos_ah                           |
| qhl_acos_ahf                          | None                         | qhmath_hvx_acos_ahf                          |
| qhl_acos_aw                           | None                         | qhmath_hvx_acos_aw                           |
| qhl_acos_f                            | qhmath_acos_f                | None                                         |
| qhl_ah_convert_aqf16                  | None                         | qhmath_hvx_ah_convert_aqf16                  |
| qhl_ah_convert_aqf32                  | None                         | qhmath_hvx_ah_convert_aqf32                  |
| qhl_ah_matrix_integrate_ab            | None                         | qhblas_hvx_ah_matrix_integrate_ab            |
| qhl_ah_matrix_matrix_mpy_ab           | None                         | qhblas_hvx_ah_matrix_matrix_mpy_ab           |
| qhl_ah_matrix_vector_mpy_ab           | None                         | qhblas_hvx_ah_matrix_vector_mpy_ab           |
| qhl_ah_vector_add_ab                  | None                         | qhblas_hvx_ah_vector_add_ab                  |
| qhl_ah_vector_integrate_ab            | None                         | qhblas_hvx_ah_vector_integrate_ab            |
| qhl_ah_vector_scaling_ab              | None                         | qhblas_hvx_ah_vector_scaling_ab              |
| qhl_ahf_convert_asf                   | None                         | qhmath_hvx_ahf_convert_asf                   |
| qhl_ahf_convert_soft_asf              | None                         | qhmath_hvx_ahf_convert_soft_asf              |
| qhl_aqf16_convert_ab                  | None                         | qhmath_hvx_aqf16_convert_ab                  |
| qhl_aqf16_convert_ah                  | None                         | qhmath_hvx_aqf16_convert_ah                  |
| qhl_aqf16_convert_ahf                 | None                         | qhmath_hvx_aqf16_convert_ahf                 |
| qhl_aqf16_convert_aqf32               | None                         | qhmath_hvx_aqf16_convert_aqf32               |
| qhl_aqf16_convert_aub                 | None                         | qhmath_hvx_aqf16_convert_aub                 |
| qhl_aqf16_convert_auh                 | None                         | qhmath_hvx_aqf16_convert_auh                 |
| qhl_aqf16_convert_auw                 | None                         | qhmath_hvx_aqf16_convert_auw                 |
| qhl_aqf16_convert_aw                  | None                         | qhmath_hvx_aqf16_convert_aw                  |
| qhl_aqf32_convert_ab                  | None                         | qhmath_hvx_aqf32_convert_ab                  |
| qhl_aqf32_convert_ah                  | None                         | qhmath_hvx_aqf32_convert_ah                  |
| qhl_aqf32_convert_aqf16               | None                         | qhmath_hvx_aqf32_convert_aqf16               |
| qhl_aqf32_convert_asf                 | None                         | qhmath_hvx_aqf32_convert_asf                 |
| qhl_aqf32_convert_aub                 | None                         | qhmath_hvx_aqf32_convert_aub                 |
| qhl_aqf32_convert_auh                 | None                         | qhmath_hvx_aqf32_convert_auh                 |
| qhl_aqf32_convert_auw                 | None                         | qhmath_hvx_aqf32_convert_auw                 |
| qhl_aqf32_convert_aw                  | None                         | qhmath_hvx_aqf32_convert_aw                  |
| qhl_asin_af                           | qhmath_asin_af               | qhmath_hvx_asin_af                           |
| qhl_asin_ah                           | None                         | qhmath_hvx_asin_ah                           |
| qhl_asin_ahf                          | None                         | qhmath_hvx_asin_ahf                          |
| qhl_asin_aw                           | None                         | qhmath_hvx_asin_aw                           |
| qhl_asin_f                            | qhmath_asin_f                | None                                         |
| qhl_atan2_af                          | qhmath_atan2_af              | None                                         |
| qhl_atan2_ah                          | qhmath_atan2_ah              | None                                         |
| qhl_atan2_f                           | qhmath_atan2_f               | None                                         |
| qhl_atan2_h                           | qhmath_atan2_h               | None                                         |
| qhl_atan_af                           | qhmath_atan_af               | qhmath_hvx_atan_af                           |
| qhl_atan_ah                           | qhmath_atan_ah               | qhmath_hvx_atan_ah                           |
| qhl_atan_ahf                          | None                         | qhmath_hvx_atan_ahf                          |
| qhl_atan_aw                           | None                         | qhmath_hvx_atan_aw                           |
| qhl_atan_f                            | qhmath_atan_f                | None                                         |
| qhl_atan_h                            | qhmath_atan_h                | None                                         |
| qhl_aub_convert_aqf16                 | None                         | qhmath_hvx_aub_convert_aqf16                 |
| qhl_aub_convert_aqf32                 | None                         | qhmath_hvx_aub_convert_aqf32                 |
| qhl_auh_convert_aqf16                 | None                         | qhmath_hvx_auh_convert_aqf16                 |
| qhl_auh_convert_aqf32                 | None                         | qhmath_hvx_auh_convert_aqf32                 |
| qhl_auw_convert_aqf16                 | None                         | qhmath_hvx_auw_convert_aqf16                 |
| qhl_auw_convert_aqf32                 | None                         | qhmath_hvx_auw_convert_aqf32                 |
| qhl_aw_convert_aqf16                  | None                         | qhmath_hvx_aw_convert_aqf16                  |
| qhl_aw_convert_aqf32                  | None                         | qhmath_hvx_aw_convert_aqf32                  |
| qhl_aw_matrix_integrate_ah            | None                         | qhblas_hvx_aw_matrix_integrate_ah            |
| qhl_aw_matrix_matrix_mpy_ah           | None                         | qhblas_hvx_aw_matrix_matrix_mpy_ah           |
| qhl_aw_matrix_vector_mpy_ah           | None                         | qhblas_hvx_aw_matrix_vector_mpy_ah           |
| qhl_aw_vector_add_ah                  | None                         | qhblas_hvx_aw_vector_add_ah                  |
| qhl_aw_vector_integrate_ah            | None                         | qhblas_hvx_aw_vector_integrate_ah            |
| qhl_aw_vector_scaling_ah              | None                         | qhblas_hvx_aw_vector_scaling_ah              |
| qhl_b_vector_self_max_ab              | None                         | qhblas_hvx_b_vector_self_max_ab              |
| qhl_b_vector_self_min_ab              | None                         | qhblas_hvx_b_vector_self_min_ab              |
| qhl_back_substitution_af              | None                         | qhblas_hvx_back_substitution_af              |
| qhl_back_substitution_aqf32           | None                         | qhblas_hvx_back_substitution_aqf32           |
| qhl_cabs_f                            | qhcomplex_cabs_f             | None                                         |
| qhl_cacos_f                           | qhcomplex_cacos_f            | None                                         |
| qhl_cacosh_f                          | qhcomplex_cacosh_f           | None                                         |
| qhl_carg_f                            | qhcomplex_carg_f             | None                                         |
| qhl_casin_f                           | qhcomplex_casin_f            | None                                         |
| qhl_casinh_f                          | qhcomplex_casinh_f           | None                                         |
| qhl_catan_f                           | qhcomplex_catan_f            | None                                         |
| qhl_catanh_f                          | qhcomplex_catanh_f           | None                                         |
| qhl_ccos_f                            | qhcomplex_ccos_f             | None                                         |
| qhl_ccosh_f                           | qhcomplex_ccosh_f            | None                                         |
| qhl_ceil_af                           | qhmath_ceil_af               | qhmath_hvx_ceil_af                           |
| qhl_ceil_ahf                          | None                         | qhmath_hvx_ceil_ahf                          |
| qhl_ceil_f                            | qhmath_ceil_f                | None                                         |
| qhl_cexp_acf                          | qhcomplex_cexp_acf           | qhcomplex_hvx_cexp_acf                       |
| qhl_cexp_f                            | qhcomplex_cexp_f             | None                                         |
| qhl_cf_vector_dot_acf                 | qhblas_cf_vector_dot_acf     | None                                         |
| qhl_cholesky_decomposition_af         | None                         | qhblas_hvx_cholesky_decomposition_af         |
| qhl_cholesky_decomposition_ah         | None                         | qhblas_hvx_cholesky_decomposition_ah         |
| qhl_cholesky_decomposition_ahf        | None                         | qhblas_hvx_cholesky_decomposition_ahf        |
| qhl_cholesky_decomposition_aqf32      | None                         | qhblas_hvx_cholesky_decomposition_aqf32      |
| qhl_cholesky_decomposition_aw         | None                         | qhblas_hvx_cholesky_decomposition_aw         |
| qhl_cimag_f                           | qhcomplex_cimag_f            | None                                         |
| qhl_clipping_af                       | qhmath_clipping_af           | qhmath_hvx_clipping_af                       |
| qhl_clipping_ah                       | qhmath_clipping_ah           | qhmath_hvx_clipping_ah                       |
| qhl_clipping_ahf                      | None                         | qhmath_hvx_clipping_ahf                      |
| qhl_clipping_aw                       | None                         | qhmath_hvx_clipping_aw                       |
| qhl_clog_acf                          | qhcomplex_clog_acf           | qhcomplex_hvx_clog_acf                       |
| qhl_clog_f                            | qhcomplex_clog_f             | None                                         |
| qhl_conj_acf                          | None                         | qhcomplex_hvx_conj_acf                       |
| qhl_conj_f                            | qhcomplex_conj_f             | None                                         |
| qhl_conv1d_af                         | None                         | qhdsp_hvx_conv1d_af                          |
| qhl_conv3x3_ab                        | None                         | qhdsp_hvx_conv3x3_ab                         |
| qhl_conv5x5_ab                        | None                         | qhdsp_hvx_conv5x5_ab                         |
| qhl_conv7x7_ab                        | None                         | qhdsp_hvx_conv7x7_ab                         |
| qhl_copysign_af                       | qhmath_copysign_af           | qhmath_hvx_copysign_af                       |
| qhl_copysign_ah                       | qhmath_copysign_ah           | None                                         |
| qhl_copysign_ahf                      | None                         | qhmath_hvx_copysign_ahf                      |
| qhl_copysign_f                        | qhmath_copysign_f            | None                                         |
| qhl_copysign_h                        | qhmath_copysign_h            | None                                         |
| qhl_cos_af                            | qhmath_cos_af                | qhmath_hvx_cos_af                            |
| qhl_cos_ah                            | qhmath_cos_ah                | qhmath_hvx_cos_ah                            |
| qhl_cos_ahf                           | None                         | qhmath_hvx_cos_ahf                           |
| qhl_cos_aw                            | None                         | qhmath_hvx_cos_aw                            |
| qhl_cos_f                             | qhmath_cos_f                 | None                                         |
| qhl_cos_fast_af                       | None                         | qhmath_hvx_cos_fast_af                       |
| qhl_cos_fast_ahf                      | None                         | qhmath_hvx_cos_fast_ahf                      |
| qhl_cos_h                             | qhmath_cos_h                 | None                                         |
| qhl_cosh_af                           | qhmath_cosh_af               | qhmath_hvx_cosh_af                           |
| qhl_cosh_ah                           | None                         | qhmath_hvx_cosh_ah                           |
| qhl_cosh_ahf                          | None                         | qhmath_hvx_cosh_ahf                          |
| qhl_cosh_aw                           | None                         | qhmath_hvx_cosh_aw                           |
| qhl_cosh_f                            | qhmath_cosh_f                | None                                         |
| qhl_cot_af                            | qhmath_cot_af                | None                                         |
| qhl_cot_f                             | qhmath_cot_f                 | None                                         |
| qhl_cpow_f                            | qhcomplex_cpow_f             | None                                         |
| qhl_cproj_f                           | qhcomplex_cproj_f            | None                                         |
| qhl_crc32_poly                        | qhdsp_crc32_poly             | None                                         |
| qhl_creal_f                           | qhcomplex_creal_f            | None                                         |
| qhl_cross_corr_af                     | None                         | qhdsp_hvx_cross_corr_af                      |
| qhl_csin_acf                          | qhcomplex_csin_acf           | qhcomplex_hvx_csin_acf                       |
| qhl_csin_f                            | qhcomplex_csin_f             | None                                         |
| qhl_csinh_f                           | qhcomplex_csinh_f            | None                                         |
| qhl_csqrt_acf                         | qhcomplex_csqrt_acf          | qhcomplex_hvx_csqrt_acf                      |
| qhl_csqrt_f                           | qhcomplex_csqrt_f            | None                                         |
| qhl_ctan_acf                          | qhcomplex_ctan_acf           | qhcomplex_hvx_ctan_acf                       |
| qhl_ctan_f                            | qhcomplex_ctan_f             | None                                         |
| qhl_ctanh_f                           | qhcomplex_ctanh_f            | None                                         |
| qhl_dilate3x3_ab                      | None                         | qhdsp_hvx_dilate3x3_ab                       |
| qhl_dilate5x5_ab                      | None                         | qhdsp_hvx_dilate5x5_ab                       |
| qhl_dilate7x7_ab                      | None                         | qhdsp_hvx_dilate7x7_ab                       |
| qhl_div_af                            | qhmath_div_af                | qhmath_hvx_div_af                            |
| qhl_div_ah                            | qhmath_div_ah                | qhmath_hvx_div_ah                            |
| qhl_div_ahf                           | None                         | qhmath_hvx_div_ahf                           |
| qhl_div_aw                            | None                         | qhmath_hvx_div_aw                            |
| qhl_div_f                             | qhmath_div_f                 | None                                         |
| qhl_div_h                             | qhmath_div_h                 | None                                         |
| qhl_erode3x3_ab                       | None                         | qhdsp_hvx_erode3x3_ab                        |
| qhl_erode5x5_ab                       | None                         | qhdsp_hvx_erode5x5_ab                        |
| qhl_erode7x7_ab                       | None                         | qhdsp_hvx_erode7x7_ab                        |
| qhl_exp10_af                          | qhmath_exp10_af              | qhmath_hvx_exp10_af                          |
| qhl_exp10_ah                          | qhmath_exp10_ah              | qhmath_hvx_exp10_ah                          |
| qhl_exp10_ahf                         | None                         | qhmath_hvx_exp10_ahf                         |
| qhl_exp10_aw                          | None                         | qhmath_hvx_exp10_aw                          |
| qhl_exp10_f                           | qhmath_exp10_f               | None                                         |
| qhl_exp10_h                           | qhmath_exp10_h               | None                                         |
| qhl_exp2_af                           | qhmath_exp2_af               | qhmath_hvx_exp2_af                           |
| qhl_exp2_ah                           | qhmath_exp2_ah               | qhmath_hvx_exp2_ah                           |
| qhl_exp2_ahf                          | None                         | qhmath_hvx_exp2_ahf                          |
| qhl_exp2_aw                           | None                         | qhmath_hvx_exp2_aw                           |
| qhl_exp2_f                            | qhmath_exp2_f                | None                                         |
| qhl_exp2_h                            | qhmath_exp2_h                | None                                         |
| qhl_exp_af                            | qhmath_exp_af                | qhmath_hvx_exp_af                            |
| qhl_exp_ah                            | qhmath_exp_ah                | qhmath_hvx_exp_ah                            |
| qhl_exp_ahf                           | None                         | qhmath_hvx_exp_ahf                           |
| qhl_exp_aw                            | None                         | qhmath_hvx_exp_aw                            |
| qhl_exp_f                             | qhmath_exp_f                 | None                                         |
| qhl_exp_h                             | qhmath_exp_h                 | None                                         |
| qhl_f_vector_dot_af                   | qhblas_f_vector_dot_af       | qhblas_hvx_f_vector_dot_af                   |
| qhl_f_vector_norm_af                  | qhblas_f_vector_norm_af      | qhblas_hvx_f_vector_norm_af                  |
| qhl_f_vector_self_max_af              | qhblas_f_vector_self_max_af  | qhblas_hvx_f_vector_self_max_af              |
| qhl_f_vector_self_min_af              | qhblas_f_vector_self_min_af  | qhblas_hvx_f_vector_self_min_af              |
| qhl_fft_complex_af                    | qhdsp_c1dfft_acf             | qhdsp_hvx_c1dfft_af                          |
| qhl_fft_complex_ah                    | qhdsp_c1dfft_ach             | qhdsp_hvx_acw_c1dfft_acub                    |
| qhl_fft_complex_ahf                   | None                         | qhdsp_hvx_c1dfft_ahf                         |
| qhl_fft_complex_opt_af                | None                         | qhdsp_hvx_c1dfft_af_asm_opt                  |
| qhl_fft_real_af                       | qhdsp_acf_r1dfft_af          | qhdsp_hvx_r1dfft_af                          |
| qhl_fft_real_ah                       | qhdsp_ach_r1dfft_ah          | qhdsp_hvx_acw_r1dfft_aub                     |
| qhl_fft_real_ahf                      | None                         | qhdsp_hvx_r1dfft_ahf                         |
| qhl_fft_real_opt_af                   | qhdsp_acf_r1dfft_af_opt      | None                                         |
| qhl_fir_af                            | qhdsp_fir_af                 | qhdsp_hvx_bkfir_af                           |
| qhl_fir_ah                            | qhdsp_fir_ah                 | qhdsp_hvx_bkfir_ah                           |
| qhl_fir_aw                            | None                         | qhdsp_hvx_bkfir_aw                           |
| qhl_fir_complex_af                    | None                         | qhdsp_hvx_fir_complex_af                     |
| qhl_fir_opt_af                        | qhdsp_fir_af_asm_opt         | None                                         |
| qhl_firdecim_af                       | qhdsp_firdecim_af            | None                                         |
| qhl_firdecim_ah                       | qhdsp_firdecim_ah            | None                                         |
| qhl_floor_af                          | qhmath_floor_af              | qhmath_hvx_floor_af                          |
| qhl_floor_ahf                         | None                         | qhmath_hvx_floor_ahf                         |
| qhl_floor_f                           | qhmath_floor_f               | None                                         |
| qhl_forward_substitution_af           | None                         | qhblas_hvx_forward_substitution_af           |
| qhl_forward_substitution_aqf32        | None                         | qhblas_hvx_forward_substitution_aqf32        |
| qhl_h_vector_dot_ab                   | None                         | qhblas_hvx_h_vector_dot_ab                   |
| qhl_h_vector_dot_ah                   | qhblas_h_vector_dot_ah       | None                                         |
| qhl_h_vector_norm_ah                  | qhblas_h_vector_norm_ah      | None                                         |
| qhl_h_vector_self_max_ah              | qhblas_h_vector_self_max_ah  | qhblas_hvx_h_vector_self_max_ah              |
| qhl_h_vector_self_min_ah              | qhblas_h_vector_self_min_ah  | qhblas_hvx_h_vector_self_min_ah              |
| qhl_hermitian_matmul_acf              | None                         | qhblas_hvx_hermitian_matmul_acf              |
| qhl_hermitian_transpose_acf           | None                         | qhblas_hvx_hermitian_transpose_acf           |
| qhl_hf_vector_dot_ahf                 | None                         | qhblas_hvx_hf_vector_dot_ahf                 |
| qhl_hf_vector_norm_ahf                | None                         | qhblas_hvx_hf_vector_norm_ahf                |
| qhl_hf_vector_self_max_ahf            | None                         | qhblas_hvx_hf_vector_self_max_ahf            |
| qhl_hf_vector_self_min_ahf            | None                         | qhblas_hvx_hf_vector_self_min_ahf            |
| qhl_hypot_af                          | None                         | qhmath_hvx_hypot_af                          |
| qhl_hypot_ah                          | None                         | qhmath_hvx_hypot_ah                          |
| qhl_hypot_ahf                         | None                         | qhmath_hvx_hypot_ahf                         |
| qhl_hypot_aw                          | None                         | qhmath_hvx_hypot_aw                          |
| qhl_hypot_f                           | qhmath_hypot_f               | None                                         |
| qhl_i_vector_norm_ah                  | None                         | qhblas_hvx_i_vector_norm_ah                  |
| qhl_i_vector_norm_aw                  | None                         | qhblas_hvx_i_vector_norm_aw                  |
| qhl_iir_af                            | qhdsp_iir_af                 | None                                         |
| qhl_iir_ah                            | qhdsp_iir_ah                 | None                                         |
| qhl_iir_biquad_af                     | None                         | qhdsp_hvx_iir_biquad_af                      |
| qhl_iir_biquad_complex_af             | None                         | qhdsp_hvx_iir_biquad_complex_af              |
| qhl_iir_opt_af                        | qhdsp_iir_af_opt             | None                                         |
| qhl_iirdecim_af                       | qhdsp_iirdecim_af            | None                                         |
| qhl_iirdecim_ah                       | qhdsp_iirdecim_ah            | None                                         |
| qhl_iirinterp_af                      | qhdsp_iirinterp_af           | None                                         |
| qhl_iirinterp_ah                      | qhdsp_iirinterp_ah           | None                                         |
| qhl_inv_af                            | None                         | qhmath_hvx_inv_af                            |
| qhl_inv_ah                            | None                         | qhmath_hvx_inv_ah                            |
| qhl_inv_ahf                           | None                         | qhmath_hvx_inv_ahf                           |
| qhl_inv_aqf32                         | None                         | qhmath_hvx_inv_aqf32                         |
| qhl_inv_aw                            | None                         | qhmath_hvx_inv_aw                            |
| qhl_lms_af                            | None                         | qhdsp_hvx_lms_af                             |
| qhl_lms_ah                            | None                         | qhdsp_hvx_lms_ah                             |
| qhl_lms_ahf                           | None                         | qhdsp_hvx_lms_ahf                            |
| qhl_lms_aw                            | None                         | qhdsp_hvx_lms_aw                             |
| qhl_log10_af                          | qhmath_log10_af              | qhmath_hvx_log10_af                          |
| qhl_log10_ah                          | qhmath_log10_ah              | qhmath_hvx_log10_ah                          |
| qhl_log10_ahf                         | None                         | qhmath_hvx_log10_ahf                         |
| qhl_log10_aw                          | None                         | qhmath_hvx_log10_aw                          |
| qhl_log10_f                           | qhmath_log10_f               | None                                         |
| qhl_log10_h                           | qhmath_log10_h               | None                                         |
| qhl_log2_af                           | qhmath_log2_af               | qhmath_hvx_log2_af                           |
| qhl_log2_ah                           | qhmath_log2_ah               | qhmath_hvx_log2_ah                           |
| qhl_log2_ahf                          | None                         | qhmath_hvx_log2_ahf                          |
| qhl_log2_aw                           | None                         | qhmath_hvx_log2_aw                           |
| qhl_log2_f                            | qhmath_log2_f                | None                                         |
| qhl_log2_h                            | qhmath_log2_h                | None                                         |
| qhl_log_af                            | qhmath_log_af                | qhmath_hvx_log_af                            |
| qhl_log_ah                            | qhmath_log_ah                | qhmath_hvx_log_ah                            |
| qhl_log_ahf                           | None                         | qhmath_hvx_log_ahf                           |
| qhl_log_aw                            | None                         | qhmath_hvx_log_aw                            |
| qhl_log_f                             | qhmath_log_f                 | None                                         |
| qhl_log_h                             | qhmath_log_h                 | None                                         |
| qhl_lu_solve_af                       | None                         | qhblas_hvx_lu_solve_af                       |
| qhl_matmul_transpose_af               | None                         | qhblas_hvx_matmul_transpose_af               |
| qhl_matrix_integrate_af               | None                         | qhblas_hvx_matrix_integrate_af               |
| qhl_matrix_integrate_ahf              | None                         | qhblas_hvx_matrix_integrate_ahf              |
| qhl_matrix_integrate_aw               | None                         | qhblas_hvx_matrix_integrate_aw               |
| qhl_matrix_inverse2x2_acf             | qhblas_matrix_inverse2x2_acf [1] | None                                         |
| qhl_matrix_inverse2x2_af              | qhblas_matrix_inverse2x2_af [1] | None                                         |
| qhl_matrix_inverse2x2_ah              | qhblas_matrix_inverse2x2_ah [1] | None                                         |
| qhl_matrix_inverse3x3_acf             | qhblas_matrix_inverse3x3_acf [1] | None                                         |
| qhl_matrix_inverse3x3_af              | qhblas_matrix_inverse3x3_af [1] | None                                         |
| qhl_matrix_inverse3x3_ah              | qhblas_matrix_inverse3x3_ah [1] | None                                         |
| qhl_matrix_inverse4x4_acf             | qhblas_matrix_inverse4x4_acf [1] | None                                         |
| qhl_matrix_inverse4x4_af              | qhblas_matrix_inverse4x4_af [1] | None                                         |
| qhl_matrix_inverse4x4_ah              | qhblas_matrix_inverse4x4_ah [1] | None                                         |
| qhl_matrix_inverse_acf                | qhblas_matrix_inverse_acf    | None                                         |
| qhl_matrix_inverse_af                 | qhblas_matrix_inverse_af     | None                                         |
| qhl_matrix_inverse_ah                 | qhblas_matrix_inverse_ah     | None                                         |
| qhl_matrix_inverse_nxn_af             | qhblas_matrix_inverse_nxn_af [1] | qhblas_hvx_matrix_inverse_nxn_af             |
| qhl_matrix_matrix_mpy_ab              | None                         | qhblas_hvx_matrix_matrix_mpy_ab              |
| qhl_matrix_matrix_mpy_af              | None                         | qhblas_hvx_matrix_matrix_mpy_af              |
| qhl_matrix_matrix_mpy_ah              | None                         | qhblas_hvx_matrix_matrix_mpy_ah              |
| qhl_matrix_matrix_mpy_ahf             | None                         | qhblas_hvx_matrix_matrix_mpy_ahf             |
| qhl_matrix_matrix_mpy_aqf32           | None                         | qhblas_hvx_matrix_matrix_mpy_aqf32           |
| qhl_matrix_matrix_mpy_aw              | None                         | qhblas_hvx_matrix_matrix_mpy_aw              |
| qhl_matrix_rdiv_af                    | None                         | qhblas_hvx_matrix_rdiv_af                    |
| qhl_matrix_sym_rank_k_update_af       | None                         | qhblas_hvx_matrix_sym_rank_k_update_af       |
| qhl_matrix_sym_rank_k_update_aqf32    | None                         | qhblas_hvx_matrix_sym_rank_k_update_aqf32    |
| qhl_matrix_transpose_aqf32            | None                         | qhblas_hvx_matrix_transpose_aqf32            |
| qhl_matrix_transpose_int32_inplace    | None                         | qhblas_hvx_matrix_transpose_int32_inplace    |
| qhl_matrix_transpose_int32_outofplace | None                         | qhblas_hvx_matrix_transpose_int32_outofplace |
| qhl_matrix_vector_mpy_ab              | None                         | qhblas_hvx_matrix_vector_mpy_ab              |
| qhl_matrix_vector_mpy_af              | None                         | qhblas_hvx_matrix_vector_mpy_af              |
| qhl_matrix_vector_mpy_ah              | None                         | qhblas_hvx_matrix_vector_mpy_ah              |
| qhl_matrix_vector_mpy_ahf             | None                         | qhblas_hvx_matrix_vector_mpy_ahf             |
| qhl_matrix_vector_mpy_aqf32           | None                         | qhblas_hvx_matrix_vector_mpy_aqf32           |
| qhl_matrix_vector_mpy_aw              | None                         | qhblas_hvx_matrix_vector_mpy_aw              |
| qhl_median3x3_ab                      | None                         | qhdsp_hvx_median3x3_ab                       |
| qhl_modexp_af                         | qhmath_modexp_af             | qhmath_hvx_modexp_af                         |
| qhl_modexp_ahf                        | None                         | qhmath_hvx_modexp_ahf                        |
| qhl_modexp_f                          | qhmath_modexp_f              | None                                         |
| qhl_polyphase_fir_decim_af            | None                         | qhdsp_hvx_polyphase_fir_decim_af             |
| qhl_polyphase_fir_decim_complex_af    | None                         | qhdsp_hvx_polyphase_fir_decim_complex_af     |
| qhl_polyphase_fir_interp_af           | None                         | qhdsp_hvx_polyphase_fir_interp_af            |
| qhl_polyphase_interleave_af           | None                         | qhdsp_hvx_polyphase_interleave_af            |
| qhl_pow_af                            | qhmath_pow_af                | qhmath_hvx_pow_af                            |
| qhl_pow_ahf                           | None                         | qhmath_hvx_pow_ahf                           |
| qhl_pow_f                             | qhmath_pow_f                 | None                                         |
| qhl_qf32_vector_dot_aqf32             | None                         | qhblas_hvx_qf32_vector_dot_aqf32             |
| qhl_rsqrt_af                          | qhmath_rsqrt_af              | qhmath_hvx_rsqrt_af                          |
| qhl_rsqrt_ah                          | qhmath_rsqrt_ah              | qhmath_hvx_rsqrt_ah                          |
| qhl_rsqrt_ahf                         | None                         | qhmath_hvx_rsqrt_ahf                         |
| qhl_rsqrt_aw                          | None                         | qhmath_hvx_rsqrt_aw                          |
| qhl_rsqrt_f                           | qhmath_rsqrt_f               | None                                         |
| qhl_rsqrt_h                           | qhmath_rsqrt_h               | None                                         |
| qhl_sigmoid_af                        | qhmath_sigmoid_af            | qhmath_hvx_sigmoid_af                        |
| qhl_sigmoid_ah                        | qhmath_sigmoid_ah            | qhmath_hvx_sigmoid_ah                        |
| qhl_sigmoid_ahf                       | None                         | qhmath_hvx_sigmoid_ahf                       |
| qhl_sigmoid_aw                        | None                         | qhmath_hvx_sigmoid_aw                        |
| qhl_sigmoid_f                         | qhmath_sigmoid_f             | None                                         |
| qhl_sigmoid_h                         | qhmath_sigmoid_h             | None                                         |
| qhl_sin_af                            | qhmath_sin_af                | qhmath_hvx_sin_af                            |
| qhl_sin_ah                            | qhmath_sin_ah                | qhmath_hvx_sin_ah                            |
| qhl_sin_ahf                           | None                         | qhmath_hvx_sin_ahf                           |
| qhl_sin_aw                            | None                         | qhmath_hvx_sin_aw                            |
| qhl_sin_f                             | qhmath_sin_f                 | None                                         |
| qhl_sin_fast_af                       | None                         | qhmath_hvx_sin_fast_af                       |
| qhl_sin_fast_ahf                      | None                         | qhmath_hvx_sin_fast_ahf                      |
| qhl_sin_h                             | qhmath_sin_h                 | None                                         |
| qhl_sinh_af                           | qhmath_sinh_af               | qhmath_hvx_sinh_af                           |
| qhl_sinh_ah                           | None                         | qhmath_hvx_sinh_ah                           |
| qhl_sinh_ahf                          | None                         | qhmath_hvx_sinh_ahf                          |
| qhl_sinh_aw                           | None                         | qhmath_hvx_sinh_aw                           |
| qhl_sinh_f                            | qhmath_sinh_f                | None                                         |
| qhl_sparse_conv_ah                    | None                         | qhdsp_hvx_sparse_conv_ah                     |
| qhl_sqrt_af                           | qhmath_sqrt_af               | qhmath_hvx_sqrt_af                           |
| qhl_sqrt_ah                           | qhmath_sqrt_ah               | qhmath_hvx_sqrt_ah                           |
| qhl_sqrt_ahf                          | None                         | qhmath_hvx_sqrt_ahf                          |
| qhl_sqrt_aqf32                        | None                         | qhmath_hvx_sqrt_aqf32                        |
| qhl_sqrt_aw                           | None                         | qhmath_hvx_sqrt_aw                           |
| qhl_sqrt_f                            | qhmath_sqrt_f                | None                                         |
| qhl_sqrt_h                            | qhmath_sqrt_h                | None                                         |
| qhl_tan_af                            | qhmath_tan_af                | qhmath_hvx_tan_af                            |
| qhl_tan_ah                            | qhmath_tan_ah                | qhmath_hvx_tan_ah                            |
| qhl_tan_ahf                           | None                         | qhmath_hvx_tan_ahf                           |
| qhl_tan_aw                            | None                         | qhmath_hvx_tan_aw                            |
| qhl_tan_f                             | qhmath_tan_f                 | None                                         |
| qhl_tan_h                             | qhmath_tan_h                 | None                                         |
| qhl_tanh_af                           | qhmath_tanh_af               | qhmath_hvx_tanh_af                           |
| qhl_tanh_ah                           | None                         | qhmath_hvx_tanh_ah                           |
| qhl_tanh_ahf                          | None                         | qhmath_hvx_tanh_ahf                          |
| qhl_tanh_aw                           | None                         | qhmath_hvx_tanh_aw                           |
| qhl_tanh_f                            | qhmath_tanh_f                | None                                         |
| qhl_vector_add_ab                     | None                         | qhblas_hvx_vector_add_ab                     |
| qhl_vector_add_af                     | qhblas_vector_add_af         | qhblas_hvx_vector_add_af                     |
| qhl_vector_add_ah                     | qhblas_vector_add_ah         | qhblas_hvx_vector_add_ah                     |
| qhl_vector_add_ahf                    | None                         | qhblas_hvx_vector_add_ahf                    |
| qhl_vector_add_aqf32                  | None                         | qhblas_hvx_vector_add_aqf32                  |
| qhl_vector_add_aw                     | None                         | qhblas_hvx_vector_add_aw                     |
| qhl_vector_div_af                     | None                         | qhblas_hvx_vector_div_af                     |
| qhl_vector_hadamard_acf               | qhblas_vector_hadamard_acf   | None                                         |
| qhl_vector_hadamard_af                | qhblas_vector_hadamard_af    | qhblas_hvx_vector_hadamard_af                |
| qhl_vector_hadamard_ah                | qhblas_vector_hadamard_ah    | None                                         |
| qhl_vector_hadamard_ahf               | None                         | qhblas_hvx_vector_hadamard_ahf               |
| qhl_vector_integrate_af               | None                         | qhblas_hvx_vector_integrate_af               |
| qhl_vector_integrate_ahf              | None                         | qhblas_hvx_vector_integrate_ahf              |
| qhl_vector_integrate_aw               | None                         | qhblas_hvx_vector_integrate_aw               |
| qhl_vector_max_ab                     | None                         | qhblas_hvx_vector_max_ab                     |
| qhl_vector_max_af                     | None                         | qhblas_hvx_vector_max_af                     |
| qhl_vector_max_ah                     | None                         | qhblas_hvx_vector_max_ah                     |
| qhl_vector_max_ahf                    | None                         | qhblas_hvx_vector_max_ahf                    |
| qhl_vector_max_aw                     | None                         | qhblas_hvx_vector_max_aw                     |
| qhl_vector_min_ab                     | None                         | qhblas_hvx_vector_min_ab                     |
| qhl_vector_min_af                     | None                         | qhblas_hvx_vector_min_af                     |
| qhl_vector_min_ah                     | None                         | qhblas_hvx_vector_min_ah                     |
| qhl_vector_min_ahf                    | None                         | qhblas_hvx_vector_min_ahf                    |
| qhl_vector_min_aw                     | None                         | qhblas_hvx_vector_min_aw                     |
| qhl_vector_scaling_af                 | qhblas_vector_scaling_af     | qhblas_hvx_vector_scaling_af                 |
| qhl_vector_scaling_ah                 | qhblas_vector_scaling_ah     | None                                         |
| qhl_vector_scaling_ahf                | None                         | qhblas_hvx_vector_scaling_ahf                |
| qhl_vector_scaling_aqf32              | None                         | qhblas_hvx_vector_scaling_aqf32              |
| qhl_vector_scaling_aw                 | None                         | qhblas_hvx_vector_scaling_aw                 |
| qhl_vector_sub_ab                     | None                         | qhblas_hvx_vector_sub_ab                     |
| qhl_vector_sub_af                     | qhblas_vector_sub_af         | qhblas_hvx_vector_sub_af                     |
| qhl_vector_sub_ah                     | qhblas_vector_sub_ah         | qhblas_hvx_vector_sub_ah                     |
| qhl_vector_sub_ahf                    | None                         | qhblas_hvx_vector_sub_ahf                    |
| qhl_vector_sub_aqf32                  | None                         | qhblas_hvx_vector_sub_aqf32                  |
| qhl_vector_sub_aw                     | None                         | qhblas_hvx_vector_sub_aw                     |
| qhl_w_vector_dot_ah                   | None                         | qhblas_hvx_w_vector_dot_ah                   |
| qhl_w_vector_dot_aw                   | None                         | qhblas_hvx_w_vector_dot_aw                   |
| qhl_w_vector_norm_ab                  | None                         | qhblas_hvx_w_vector_norm_ab                  |
| qhl_w_vector_self_max_aw              | None                         | qhblas_hvx_w_vector_self_max_aw              |
| qhl_w_vector_self_min_aw              | None                         | qhblas_hvx_w_vector_self_min_aw              |

</details>


## Architectural Highlights

- **One repository for scalar and HVX.** Kernels are grouped into four libraries:
  Math (`qhmath`), BLAS (`qhblas`), Complex (`qhcomplex`), and DSP (`qhdsp`).
  Each library has a scalar and an HVX (`_hvx`) variant, built as a separate
  static library, so an application links only what it uses.

- **One test source for both implementations.** Google Test cases and the
  kernel benchmarks are written once and built for both scalar and HVX, so the
  two variants are always checked against the same cases.

- **Multithreaded benchmarking.** Kernels are benchmarked on a worker pool,
  with a configurable thread count (1, 2, 4, or 8 depending on max no of threads supported), 
  so you can measure how performance scales across hardware threads.

- **Scalable across DSP architectures.** One source tree builds for Hexagon v68
  through v85. Kernels that rely on newer instructions are guarded by architecture macros.

- **Built for contributions.** Pull requests are checked automatically: every new
  test must be registered before CI runs it. [CONTRIBUTING.md](CONTRIBUTING.md) and
  [GUIDELINES.md](GUIDELINES.md) describe the workflow and coding rules.
  

## Folder Structure

The following directory layout shows how scalar and vector kernels, tests, and supporting scripts are organized within QHL HUB: 

```

HEXAGON_SDK_ROOT/
└── libs/
    └── qhl/
        ├── scalar/             # Scalar library implementations
        │   ├── inc/            # Public headers (qhblas, qhcomplex, qhdsp, qhmath)
        │   ├── src/            # Source implementations
        │   ├── performance/    # Performance benchmarks
        │   ├── CMakeLists.txt
        ├── vector/             # HVX vector library implementations
        │   ├── inc/            # Public headers (qhblas_hvx, qhcomplex_hvx, qhdsp_hvx, qhmath_hvx)
        │   ├── src/            # Source implementations
        |   ├── performance/    # Performance benchmarks
        │   ├── CMakeLists.txt
        ├── tests/              # Unified test suite
        ├── scripts/            # Build and test automation scripts
        ├── docs/               # Documentation and kernel lists
        ├── examples/           # Usage examples
    |── README.md
    |── CONTRIBUTING.md
    |── GUIDELINES.md


```

## Prerequisites
QHLHub requires Hexagon SDK for building and running the respective kernels, and is supported from **Hexagon SDK 6.5.0.0** onwards.
Hexagon SDK is a software development kit that enables embedded developers to access embedded computing resources on the Hexagon NPU. Please refer to below link to download Hexagon SDK
https://www.qualcomm.com/developer/software/hexagon-npu-sdk

After installing the latest Hexagon SDK version, follow the below steps: 
- Run the **setup script** provided with the SDK. 
- Verify that your **Python version is 3.11 or greater**: ```bash python --version```
- Remove the legacy qhl folder from HEXAGON_SDK_ROOT/libs, and clone this project under the same location.


## Naming convention

QHL HUB follows a consistent naming convention for all library functions to ensure clarity and maintainability across scalar and vector implementations.
The general format is:

qhl_[_<output_format>]_<function_description>_<input_format>
- `<output_format>` is optional and used only when the input and output formats differ.
- `<function description>` provides a brief description of the operation.
- `<input_format>` specifies the format of the primary input argument.

### Allowed Variants

| Variant        | Allowed values         |
|----------------|------------------------|
| output_format  | af, ah, ach, acf, f, h |
| input_format   | af, ah, ach, acf, f, h |


### Abbreviation Reference

| Abbreviation | Description                                                |
|--------------|------------------------------------------------------------|
| a            | array                                                      |
| c            | complex                                                    |
| f            | single‑precision float                                     |
| hf           | half‑precision float                                       |
| h            | fixed‑point or integer type (commonly 16‑bit, but not always) |

**Note:** When a function takes multiple input arguments, the `input_format` refers only to the format of the main argument.

Example: qhl_abs_h: It takes a 16‑bit fixed‑point integer as input and returns its absolute value as a 16‑bit unsigned integer.


## Build instructions

QHL HUB supports building both **scalar** and **vector** libraries.

### Build Scalar Libraries
To build all scalar libraries, run:

    cd $HEXAGON_SDK_ROOT/libs/qhl/scalar
    build_cmake hexagon DSP_ARCH=v85

### Build Vector Libraries
To build all vector libraries, run:

    cd $HEXAGON_SDK_ROOT/libs/qhl/vector
    build_cmake hexagon DSP_ARCH=v85

### Clean Build 
To clean all binaries, run:

    build_cmake hexagon_clean DSP_ARCH=v85

### Build artifacts
After a successful build, binaries are generated under:

    $HEXAGON_SDK_ROOT/libs/qhl/scalar/
    $HEXAGON_SDK_ROOT/libs/qhl/vector/

### Building with upstream LLVM (no Hexagon SDK)

QHL also ships a top-level CMake build that cross-compiles the
libraries with plain clang + lld.  No `HEXAGON_SDK_ROOT`, no
`hexagon_fun.cmake` - just an LLVM toolchain that knows the Hexagon
target (upstream clang/lld from 18 onwards).

    sudo apt install clang lld cmake                # or apt.llvm.org
    cmake -DCMAKE_C_COMPILER=clang -B build
    cmake --build build

Produces the eight static archives (`libqhmath.a`, `libqhmath_hvx.a`,
...) under `build/`.

Useful options:

| Option                 | Default | Effect                                         |
|------------------------|---------|------------------------------------------------|
| `QHL_HEXAGON_ARCH`     | `v68`   | Hexagon sub-architecture (`v68`, `v73`, `v79`) |
| `QHL_SHARED`           | `OFF`   | Build `.so` instead of `.a`                    |
| `QHL_BUILD_SAMPLES`    | `OFF`   | Build the `qhl_smoke` fastrpc demo             |

The build pulls stdint.h / math.h / etc. from the host multiarch
sysroot - there is no standalone Hexagon sysroot in upstream LLVM.
`hexagon-shim/` carries a handful of header replacements that paper
over the gap (`bits/wordsize.h` for ILP32, `bits/math-vector.h` to
drop aarch64 SVE types, and a trimmed `math.h` / `hexagon_cache.h`).

### Installing and consuming through pkg-config

    cmake --install build --prefix /usr

installs the libraries to `${libdir}`, the public headers under
`${includedir}/qhl/`, and two pkg-config modules:

| Module    | Libraries                                                 |
|-----------|-----------------------------------------------------------|
| `qhl`     | `libqh{math,complex,blas,dsp}.a`                          |
| `qhl-hvx` | `libqh{math,complex,blas,dsp}_hvx.a` (Requires: qhl)      |

Downstream users build their skel against the installed QHL by
asking pkg-config for the include and link flags:

    clang --target=hexagon -mv68 -mhvx \
        $(pkg-config --cflags qhl-hvx) \
        my_skel.c \
        $(pkg-config --libs qhl-hvx) \
        -fuse-ld=lld -shared -nostartfiles -nodefaultlibs \
        -o libmy_skel.so

Consumers supply `--target=hexagon` and `-m<arch>` themselves; the
pkg-config files carry only `-I` and `-L/-l` flags.

### End-to-end sample: qhl_smoke

`samples/qhl_smoke/` is a complete fastrpc demo that invokes
`qhmath_hvx_sin_af` on the CDSP and cross-checks the result against
glibc `sinf()` on the host.  Build it with:

    sudo apt install gcc-aarch64-linux-gnu           # cross headers
    # also need: qaic (github.com/qualcomm/QAIC), libcdsprpc, FastRPC headers
    cmake -DCMAKE_C_COMPILER=clang -DQHL_BUILD_SAMPLES=ON -B build
    cmake --build build

The resulting `libqhl_smoke_skel.so`, `libqhl_smoke_stub.so` and
`qhl_smoke_test` demonstrate the recommended consumer pattern for
distro-packaged QHL: the skel links the QHL CMake target by name;
out-of-tree consumers would reach for `pkg-config` instead.

## Running an Example 

After building the libraries, you can run the generated binaries using the **Run Main on Hexagon Utility**. Below are examples for running on the **target device** and on the **Hexagon Simulator** for `qhl_abs_af` kernel.

### On Target Device
#### 1. Create directory and set up runtime
```bash
adb shell mkdir -p /vendor/qhl/qhmath
adb shell cp -v //vendor/bin/run_main_on_hexagon /vendor/qhl/qhmath/
adb shell chmod 777 /vendor/qhl/qhmath/run_main_on_hexagon
```
#### 2. Push test binary
```bash
adb push C:\Qualcomm\Hexagon_SDK\6.7.0.0\libs\qhl\scalar\tests/output/dsp/qhmath/test_abs_af_qhl.so /vendor/qhl/qhmath
```
#### 3. Configure DSP environment
```bash
echo 0x1f > /vendor/lib/rfsa/dsp/sdk/run_main_on_hexagon.farf
```
#### 4. Execute the kernel
```bash
export DSP_LIBRARY_PATH=/vendor/lib/rfsa/dsp/sdk && cd //vendor/qhl/qhmath && ./run_main_on_hexagon 3 //vendor/qhl/qhmath/test_abs_af_qhl.so unsigned_pd=1
```
### On Hexagon Simulator
```powershell
C:\Qualcomm\Hexagon_SDK\6.7.0.0\tools\HEXAGON_Tools\21.0.04\Tools\bin\hexagon-sim -mv73na_1 --quiet --simulated_returnval --usefs C:\Qualcomm\Hexagon_SDK\6.7.0.0\libs\qhl\scalar\hexagon_ReleaseG_toolv21_v85 --cosim_file C:\Qualcomm\Hexagon_SDK\6.7.0.0\libs\qhl\scalar\hexagon_ReleaseG_toolv21_v85\q6ss.cfg --l2tcm_base 0xd800 --subsystem_base 0xFC90 --rtos C:\Qualcomm\Hexagon_SDK\6.7.0.0\libs\qhl\scalar\hexagon_ReleaseG_toolv21_v85/osam.cfg C:\Qualcomm\Hexagon_SDK\6.7.0.0\rtos\qurt\computev73\sdksim_bin\runelf.pbn -- C:\Qualcomm\Hexagon_SDK\6.7.0.0\libs\run_main_on_hexagon\ship\hexagon_toolv21_v85\run_main_on_hexagon_sim -- C:\Qualcomm\Hexagon_SDK\6.7.0.0\libs\qhl\scalar\tests\output\sim\qhmath\test_abs_af_qhl.so 
```



## Running unit tests

Each library includes both **accuracy tests** and **benchmark tests** to ensure correctness and performance. All tests are implemented using the **gtest framework** for robustness and maintainability.
The script `run_tests.py`, located in: `$HEXAGON_SDK_ROOT/libs/qhl/scripts/` is used to invoke the test cases on both **target** and the **simulator**.

It automates the following steps: 
- Runs accuracy tests on simulator and Target.
- Runs benchmark tests on Simulator and Target.
- Runs tests from a specific sub-library (math/blas/dsp etc), or a single test as per user's choice. 
- Validates results via gtest framework.

### Usage
 
```
usage: run_tests.py [-h] --arch {v68,v69,v73,v75,v79,v81,v85} [--sim] [--clean] [--benchmark]
                    [--test TEST] [--domain DOMAIN] [--unsigned-pd {0,1}] [--hvx] [--LE]
                    [--thread NUM_OF_THREADS]
```
 
**Note:** `--arch` is mandatory for running the script
 
**Options:**
 
| Option | Description |
|--------|-------------|
| `-h, --help` | Show help message and exit |
| `--arch {v68,v69,v73,v75,v79,v81,v85}` | Specify DSP architecture version (required) |
| `--sim` | Run tests on the simulator (default: False) |
| `--clean` | Clean the build (default: False) |
| `--benchmark` | Run only benchmark tests (default: False) |
| `--test TEST` | Run either a library or a single test (default: None) |
| `--domain DOMAIN` | Specify the domain on which test needs to be run (default: 3) |
| `--unsigned-pd {0,1}` | Specify to run test on unsigned PD (default: None) |
| `--hvx` | Build and run only HVX testcases (default: False) |
| `--LE` | Use if device HLOS is Linux Embedded. Do not use with Linux Android (default: False) |
| `--thread NUM_OF_THREADS` | Specify the number of threads to run kernels (default:None)

### Examples
- **Run accuracy tests for all libraries on target**
    ```bash
    python run_tests.py --arch v85
    ```
- **Run accuracy tests for all libraries on simulator**
    ```bash
    python run_tests.py --arch v85 --sim
    ```
- **Run benchmark tests for all libraries**
    ```bash
    python run_tests.py --arch v85 --benchmark
    ```
- **Run tests for a specific library**
    ```bash
    python run_tests.py --arch v85 --test qhblas
    ```
- **Run a specific test**
	```bash
    python run_tests.py --arch v85 --test qhl_abs_af
	```
    ***Note:*** Please refer to [Kernel List](#list-of-kernels-in-qualcomm-hexagon-library) for the test-name list.
    
## Contributing to QHL HUB

We welcome contributions from the community! QHL HUB is designed to be extensible, allowing developers to contribute new kernels, performance improvements, bug fixes, and documentation enhancements.

You can contribute:
- **New Kernels** - Scalar and/or HVX implementations covering Math/BLAS/CV/Imaging and other workloads.
- **Performance Improvements** - Optimizations, assembly rewrites, or better algorithms
- **Bug Fixes** - Corrections for incorrect outputs or edge-case handling
- **Test Improvements** - Enhanced test coverage and edge cases

For detailed information on how to contribute, please refer to:
- **[CONTRIBUTING.md](CONTRIBUTING.md)** - Complete development workflow, setup instructions, and submission process
- **[GUIDELINES.md](GUIDELINES.md)** - Coding standards, naming conventions, file organization, and requirements

### Roadmap

**Note:** The 'QHL Hub' would be updated on a regular basis as changes are made.
 
Upcoming milestones include:
- **HLX/HMX Scalability**: Extend the framework, without redesign, to support other Hexagon accelerators
  
- **Mojo & Ripple Support**: Seamless integration with emerging programming models such as Mojo, Ripple, and future DSP ecosystems 
 
- **Expanded Kernel Coverage**: Include optimised ML/LLM workloads for On-Device AI, cater to diverse workloads.
 
- **CMake Migration** : Fully transition to a CMake-based build system across all project levels for improved portability, maintainability and integration.
 
- **GenAI Integration** : Integrate GenAI-powered workflows/skills for kernel generation, optimization, validation, and developer assistance.
  
- **Infrastructure Enhancements** :   Improve automation, CI/CD, and benchmarking infrastructure to support scalable community-driven development.
- 
## License

This project is licensed; see LICENSE.txt for the license terms and NOTICE.txt for attribution notices. By contributing or using this repository, you agree to the terms outlined therein.
