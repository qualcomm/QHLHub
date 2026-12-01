# QHL Coding Guidelines

This document defines the naming conventions, file layout, coding style, test requirements, registry format, and build integration rules for every contribution to QHL. Reviewers and CI enforce these rules. For the step-by-step workflow, see [CONTRIBUTING.md](CONTRIBUTING.md).

The key words below mean:

| Word | Meaning |
|---|---|
| **must** | A hard requirement. The PR is blocked without it. |
| **should** | A strong default. Justify any deviation in the PR. |
| **may** | Optional. |

Rules apply to new and changed code. Existing code doesn't have to be reformatted to meet them.

## Table of Contents

- [Naming Conventions](#naming-conventions)
- [File Layout Conventions](#file-layout-conventions)
- [File Header](#file-header)
- [C Coding Style](#c-coding-style)
- [Hexagon Assembly Guidelines](#hexagon-assembly-guidelines)
- [HVX Implementation Guidelines](#hvx-implementation-guidelines)
- [Public Header Conventions](#public-header-conventions)
- [Test Requirements](#test-requirements)
- [Kernel Registry](#kernel-registry)
- [Build System Integration](#build-system-integration)

---

## Naming Conventions

### Function names

All public functions **must** follow this pattern:

```
<library>[_hvx]_[<output_format>_]<operation>_<input_format>
```

| Part | Values | Notes |
|---|---|---|
| `<library>` | `qhmath`, `qhblas`, `qhcomplex`, `qhdsp` | A `qhdsp` sub-library (`fft`, `filters`, ...) is a directory, not part of the name |
| `_hvx` | Present for HVX kernels, absent for scalar kernels | Becomes part of the library name: `qhmath_hvx`, `qhblas_hvx` |
| `<output_format>` | A format suffix (see below) | Only when the output format differs from the input format |
| `<operation>` | Lower-case words joined by `_` | e.g. `abs`, `sin`, `vector_add`, `matrix_matrix_mpy`, `convert` |
| `<input_format>` | A format suffix (see below) | The format of the primary input |

Scalar and HVX variants of the same kernel **must** use the same `<operation>_<input_format>` part, so they share one test file and one registry entry: `qhmath_sin_ahf` ↔ `qhmath_hvx_sin_ahf`.

### Format suffixes

A suffix is an optional `a` (array) prefix followed by an element type:

| Element type | Meaning | C type |
|---|---|---|
| `f` | 32-bit IEEE float | `float` |
| `hf` | 16-bit IEEE half float | `__fp16` |
| `sf` | 32-bit IEEE float (used in qfloat conversions to contrast with `qf32`) | `float` |
| `qf32` | Hexagon 32-bit qfloat | `qf32_t` |
| `qf16` | Hexagon 16-bit qfloat | `qf16_t` |
| `w` | Signed 32-bit integer or fixed point | `int32_t` |
| `h` | Signed 16-bit integer or fixed point | `int16_t` |
| `b` | Signed 8-bit integer | `int8_t` |
| `uw`, `uh`, `ub` | Unsigned 32-, 16-, 8-bit integer | `uint32_t`, `uint16_t`, `uint8_t` |
| `cf` | Complex float | `float complex` |
| `chf` | Complex half float | `qhl_cfloat16_t` |

When a fixed-point kernel uses a specific Q format (e.g. Q15), its header comment **must** state it.

**Examples from the current headers:**

| Function | Reads as |
|---|---|
| `qhmath_abs_f` | qhmath, absolute value, one float |
| `qhmath_abs_af` | qhmath, absolute value, array of floats |
| `qhmath_hvx_sin_ahf` | qhmath HVX, sine, array of half floats |
| `qhblas_hvx_vector_add_ab` | qhblas HVX, vector add, arrays of int8 |
| `qhblas_hvx_ah_vector_add_ab` | qhblas HVX, vector add, int8 arrays in → **int16** array out |
| `qhmath_hvx_aqf32_convert_asf` | qhmath HVX, convert, float array in → qf32 array out |

### Array functions

Every array function, scalar or HVX, **must**:
- take the input pointer(s), then the output pointer(s), then a `uint32_t` size or dimension;
- return `int32_t`: `0` on success, or `-1` if any pointer is `NULL` or the size is `0`.

### Test, benchmark, and registry names

For a kernel `<library>[_hvx]_<rest>`:

| Artifact | Pattern | Example for `qhmath_abs_af` |
|---|---|---|
| Accuracy test source | `tests/<library>/test_<rest>.cpp` | `tests/qhmath/test_abs_af.cpp` |
| Benchmark source | `tests/<library>/bench_<rest>.c` | `tests/qhmath/bench_abs_af.c` |
| Test binary | `test_<rest>_qhl` | `test_abs_af_qhl` |
| Benchmark binary | `bench_<rest>_qhl` | `bench_abs_af_qhl` |
| Registry key | `qhl_<rest>` | `qhl_abs_af` |

`<rest>` drops both the library and the `_hvx` suffix, so the scalar and HVX variants share the test sources, binaries, and registry key. `verify_test_cases.py` derives the registry key from the test file name in exactly this way, so a file name that doesn't follow the pattern fails CI.

---

## File Layout Conventions

New files **must** go in these directories:

```
scalar/
  inc/<library>/<library>.h            ← scalar public header
  src/<library>/                       ← .c and .S implementations
  src/qhdsp/<sub-library>/             ← qhdsp implementations
  src/internal/                        ← private helpers (not public API)

vector/
  inc/<library>_hvx/<library>_hvx.h    ← HVX public header
  inc/internal/                        ← private HVX helpers
  src/<library>_hvx/                   ← HVX .c implementations
  src/<library>_hvx/xqf/               ← qfloat variants, where the library uses them
  src/qhdsp_hvx/<sub-library>/         ← qhdsp HVX implementations

tests/
  <library>/                           ← test_*.cpp and bench_*.c, shared by scalar and HVX
  qhdsp/<sub-library>/                 ← plus test_data/ where a test needs input files
  common/{scalar,vector}/              ← shared test helpers
  inc/{scalar,vector}/                 ← test headers and benchmark macros
```

- Source file names **must** match the function name. For example, `qhmath_hvx_sin_ahf` goes in `vector/src/qhmath_hvx/qhmath_hvx_sin_ahf.c`.
- Put one public kernel in each source file. Private helpers used only by that kernel **may** be `static` in the same file.
- You **must not** create new library or sub-library directories without an agreed issue, because adding one touches five files. See [CONTRIBUTING.md](CONTRIBUTING.md#adding-a-new-library-or-sub-library).
- Build products (`tests/output/`, `hexagon_ReleaseG_*/`, `test_results/`, `test_config.json`) **must not** be committed.

---

## File Header

Every `.c`, `.S`, `.cpp`, `.h`, `.py`, and `Makefile` **must** start with the license header used throughout the tree:

```c
/*
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
```

```python
# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear
```

- Don't add a year, "Proprietary", or "Confidential" wording. The SPDX line is the license.
- Don't add a Doxygen `@file` block to source files. Public API documentation lives in the public header (see [Public Header Conventions](#public-header-conventions)).
- An implementation file **should** have a short comment after the header if the algorithm, polynomial or table source, or a precision trade-off isn't obvious from the code.

---

## C Coding Style

These rules apply to scalar C, HVX C, and test code.

**Language and portability**
- Library code is C99. Test code is C++14, as built by `tests/Makefile`.
- Use the fixed-width types from `<stdint.h>` (`int16_t`, `uint32_t`, ...) for every integer whose width matters. Use `uint32_t` for sizes and counts.
- Kernels **must not** depend on the C library beyond `<stdint.h>`, `<stddef.h>`, and `<math.h>` constants and macros. Test code is built with `-fno-builtin` .
- Kernels **must not** allocate memory dynamically (`malloc`/`free`). Callers own all buffers.
- Kernels **must not** use mutable global or `static` state. They **must** be reentrant, so worker-pool threads can call them.

**Formatting**
- Indent with 4 spaces. Don't use tabs.
- Put the opening brace of a function on its own line. Control-flow braces **may** go on the same line, but be consistent within a file.
- Always use braces, even around a single-statement body.
- New code **should** keep lines to 120 columns or fewer.

**Naming inside a file**
- Local variables and static functions use `lower_snake_case`.
- Macros and constants use `UPPER_SNAKE_CASE`. Macros in public headers use the library prefix (`QHMATH_`, `QHBLAS_`, ...).
- Small helpers on the hot path **should** be `static inline`.

**Correctness**
- Validate pointer and size arguments at the top of every public array function, and return `-1` early.
- Mark read-only inputs `const`. Use `restrict` only when the function really requires non-aliasing buffers, and document that in the header.
- Fixed-point code **must not** have undefined behaviour: no left shifts of negative values and no signed overflow. Use Hexagon saturating intrinsics where saturation is intended.
- Comments explain *why*, not *what*.

---

## Hexagon Assembly Guidelines

- **File extension:** `.S` (uppercase), so the C preprocessor runs and the CMake globs pick the file up.
- **Alignment:** Every function **must** begin with `.p2align 2`. Hot entry points **should** add `.p2align 4,,15` to align to 16 bytes when the padding is small.
- **Symbol declarations:** Every public function **must** have `.global <name>` and `.type <name>, @function`.
- **Size directive:** End every function with `.size <name>, .-<name>`. Without it, profilers and debuggers attribute cycles to the wrong symbol.
- **Calling convention:** Follow the Hexagon ABI.
  - `r0`–`r5` carry arguments, and `r0`/`r1` carry the return value.
  - `r16`–`r27` and `r29`–`r31` are callee-saved. Save and restore any you use.
  - Keep the stack 8-byte aligned.
- **Packets:** Group independent instructions into `{ ... }` packets. Comment scheduling choices that aren't obvious (for example, why a load is hoisted).
- **Comments:** Don't restate the instruction. Explain register allocation, loop structure, and numerical choices.

Minimal skeleton:

```asm
/*
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
    .text
    .p2align 2
    .p2align 4,,15
    .global qhmath_example_f
    .type   qhmath_example_f, @function

qhmath_example_f:
    {
        r0 = sfmpy(r0, r0)
        jumpr r31
    }
    .size qhmath_example_f, .-qhmath_example_f
```

See [`examples/qhmath_example_af.S`](examples/qhmath_example_af.S) for an annotated version.

---

## HVX Implementation Guidelines

- **Intrinsics:** Use HVX intrinsics (`<hexagon_types.h>`, `<hexagon_protos.h>`, `<hvx_hexagon_protos.h>`) rather than inline assembly. Assembly is acceptable when a PR shows a measured gain.
- **Target:** v68 and later, in 128-byte HVX mode (`-mhvx -mhvx-length=128B`). One `HVX_Vector` is 128 bytes (32 floats), and one `HVX_VectorPair` is 256 bytes.
- **Newer instructions:** Code that needs a newer architecture **must** be guarded with `#if __HVX_ARCH__ >= <n>`, as existing kernels do for v79, and the header comment **must** say so.
- **Alignment:** Kernels **must** produce correct results for unaligned pointers, and **may** take a faster path for 128-byte-aligned buffers. Document any alignment requirement in the public header ("No alignment constraints" when there are none).
- **Any size:** Kernels **must** produce correct results for every `size` ≥ 1, including sizes that aren't a multiple of the vector length. They **must not** write past `size` elements.
  - For hot kernels, **should** handle the tail inside the vector code, with a predicated or partial store (for example `Q6_V_vmux_QVV` with a `vstu_variable`-style store, as most existing kernels do).
  - A scalar tail loop, as in [`examples/qhmath_hvx_example_af.c`](examples/qhmath_hvx_example_af.c), is acceptable when the tail cost doesn't matter.
- **qfloat:** If the kernel computes in qf16/qf32 internally, convert back to IEEE at the API boundary, unless the output format suffix says the output is qfloat. Put qfloat-specific variants under `xqf/` in libraries that already use it.
- **Signature:** Array HVX functions follow the scalar convention `(input(s), output(s), size)` and return `int32_t`.
- **HVX and VTCM resources:** Kernels **must not** acquire or release the HVX context or VTCM themselves. The caller owns them. A kernel that needs VTCM **must** take it as an argument.

---

## Public Header Conventions

- Put all public types and function declarations in `scalar/inc/<library>/<library>.h` or `vector/inc/<library>_hvx/<library>_hvx.h`. Private helpers go in `internal/` headers, which public headers **must not** include.
- Every header **must** have an include guard named after the file, in the existing style: `#ifndef _QHMATH_HVX_H` / `#define _QHMATH_HVX_H`.
- Every header **must** use `extern "C"` guards, so the C++ tests can use it:
  ```c
  #ifdef __cplusplus
  extern "C" {
  #endif
  // declarations
  #ifdef __cplusplus
  }
  #endif
  ```
- Group declarations under the existing `@defgroup` blocks. Every public function **must** have a Doxygen comment in the existing style:
  ```c
  /**
   * @brief       HVX function that computes the sine for the elements of 16-bit floating-point array
   *              and stores the result in the 16-bit float output array.
   * @param[in]   input           Input array of 16-bit float values. No alignment constraints.
   * @param[out]  output          Output array of 16-bit float values where results will be stored.
   * @param[in]   size            Number of elements in input/output array.
   * @return      Function status: returns 0 on successful execution, otherwise -1.
   */
  int32_t qhmath_hvx_sin_ahf(__fp16 *input, __fp16 *output, uint32_t size);
  ```
  Add `@note` for valid input range, accuracy (for example "max error 2 ULP for |x| <= 2π"), Q format, or architecture requirements.
- For parameters that require 8-byte alignment, use the existing aligned-type macros (`float_a8_t`, `int16_a8_t`, `int32_a8_t`, `cfloat_a8_t`). Don't redefine them; include the header that already defines them.
- Changing an existing public prototype is an API break. Discuss it in an issue first.

---

## Test Requirements

### Structure

- Accuracy tests **must** be C++ using Google Test. Benchmarks **must** be C.
- A single source file covers both variants. Select the variant with the established guard style:
  ```cpp
  #if (RUN_ON_HVX == 1)
      #include "qhmath_hvx.h"
  #else
      #include "qhmath.h"
  #endif
  ```
- Every `.cpp` test is compiled with the precompiled `tests/pch.h`, which provides `<gtest/gtest.h>` and common standard headers. Keep including what the test uses. **Don't** add QHL or Hexagon headers to `pch.h`, because they would leak into every test under `-Werror`.
- A test that reads input files keeps them under `tests/<library>/test_data/`. The runner pushes them to the device; add the library to the runner's test-data list if it isn't already there.

### Required accuracy cases

**Scalar floating-point functions:**

| Category | Examples |
|---|---|
| Normal positive values | `1.0f`, `100.0f`, `0.5f` |
| Normal negative values | `-1.0f`, `-100.0f` |
| Signed zero | `0.0f`, `-0.0f` (check the sign of the result where it matters) |
| Domain boundaries | Values at, and just beyond, the valid input range |
| Subnormals | `FLT_MIN / 2`, where the function is defined for them |
| IEEE special values | `NAN`, `INFINITY`, `-INFINITY` |

**Fixed-point functions:** `0`, `1`, `-1`, the type's limits (for example `INT16_MAX` / `INT16_MIN`), and inputs that would overflow without saturation.

**Array functions (scalar and HVX):**

| Category | Expected result |
|---|---|
| Representative random input array | Matches the reference within tolerance |
| `size` of 1, less than one vector, and not a multiple of the vector length (e.g. 31, 127, 129 for float) | Matches the reference; elements after `size` are unchanged |
| Unaligned input/output pointers (HVX) | Matches the reference |
| `NULL` input pointer | Returns `-1` |
| `NULL` output pointer | Returns `-1` |
| `size == 0` | Returns `-1` |

To check that nothing is written past `size`, fill the output buffer with a sentinel value first, then check the elements after `size`.

### Reference and tolerance

- Compare against a high-precision reference (for example `double` libm) rather than hard-coded outputs, unless the expected value is exact.
- `EXPECT_FLOAT_EQ` allows up to 4 ULP. Use it only where that tolerance is intended.
- For transcendental and approximated functions, use `EXPECT_NEAR` with a tolerance taken from the documented error bound, or compare the ULP distance directly. Report the measured maximum error in the PR.
- For `NAN` results, use `EXPECT_TRUE(std::isnan(result))`. For infinities, use `EXPECT_TRUE(std::isinf(result))` and check the sign with `std::signbit`.
- Seed random generators with a fixed value, so failures can be reproduced.
- A test **must** report failure through its return value. Runners rely on it: a nonzero `main()` result shows up as `Error: Main on Hexagon DSP returned <n>` on device, and as a nonzero exit code on the simulator.

### Benchmarks

Benchmarks are required for new kernels and for performance changes.

- Scalar math benchmarks use the macros in `tests/inc/scalar/qhmath_test.h`:
  - Define at least one input range with `range_float_t ranges[] = { {lo, hi}, ... }`, covering the typical input domain.
  - Use `BENCH_TFUN_F1` (one argument) or `BENCH_TFUN_F2` (two arguments), with the matching `_INIT` macro.
- Other libraries follow the existing benchmarks in the same directory, using `tests/inc/{scalar,vector}/qhl_common.h` and `qhl_worker_pool_frame.h`.
- Report **cycles per call** for scalar kernels and **cycles per element** for array kernels.
- You **may** compare against a reference library (`BENCH_OPENLIBM`, `BENCH_MUSL`, ...) behind `#ifdef` guards.
- Multithreaded benchmarks get their thread count from the runner (`--thread`). If a kernel can't be split across threads, add its benchmark to the runner's non-multithreaded list, so it is skipped instead of reported incorrectly.

---

## Kernel Registry

Every kernel **must** have an entry in [`scripts/dictionary_kernels.py`](scripts/dictionary_kernels.py).
- `run_tests.py --test <key>` uses it to find a kernel's tests.
- CI (`verify_test_cases.py`) uses it to check that changed test files are registered.

**Format.** One entry covers the scalar and HVX variants:

```python
'qhl_<rest>': {'lib': '<library>',
               'accuracy': 'test_<rest>_qhl',
               'benchmark': 'bench_<rest>_qhl'},
```

| Field | Value |
|---|---|
| Key | `qhl_` + the function name without the library and `_hvx` (see [naming](#test-benchmark-and-registry-names)) |
| `lib` | The scalar library name, without `_hvx`: `qhmath`, `qhblas`, `qhcomplex`, or `qhdsp/<sub-library>`. It **must** match the test's directory under `tests/`. |
| `accuracy` | Test binary name, without extension, or `None` if no accuracy test exists |
| `benchmark` | Benchmark binary name, without extension, or `None` if no benchmark exists |

Example:

```python
'qhl_abs_af': {'lib': 'qhmath',
               'accuracy': 'test_abs_af_qhl',
               'benchmark': 'bench_abs_af_qhl'},
```

Rules:
- Every name you register **must** have a source file. A name without a source makes `run_tests.py --test` fail inside `make` with "No rule to make target". Use `None` instead.
- Add new entries at their alphabetical position. The existing file isn't fully sorted; don't re-sort it in a feature PR.
- Don't register separate `_hvx` entries. The runner appends `_hvx` to `lib` when you pass `--hvx`.

**What CI checks.** For each changed `test_*`/`bench_*` file, `verify_test_cases.py` checks:
- the file is in a known `tests/<library>/` directory;
- the key `qhl_<rest>` exists;
- `lib` matches the directory;
- the `accuracy` or `benchmark` field names `test_<rest>_qhl` / `bench_<rest>_qhl`.

It doesn't check kernel sources, headers, or unchanged entries.

---

## Build System Integration

### Libraries

Libraries are built with CMake (`scalar/CMakeLists.txt`, `vector/CMakeLists.txt`) through the SDK's `build_cmake hexagon DSP_ARCH=<arch>`, into `scalar/` or `vector/hexagon_ReleaseG_<tools>_<arch>/`. Sources are collected with `file(GLOB ...)`:

```cmake
file(GLOB qhmath_SRCS src/qhmath/*.S src/qhmath/*.c)
file(GLOB qhmath_hvx_SRCS src/qhmath_hvx/*.c src/qhmath_hvx/xqf/*.c)
```

- A new `.c` or `.S` file in an **existing** globbed directory needs no CMake change.
- Globs are evaluated when CMake configures, so delete the `hexagon_ReleaseG_<tools>_<arch>/` build directory after adding a file. `run_tests.py --clean` does **not** do this.
- The `qhdsp` / `qhdsp_hvx` globs list each sub-directory explicitly. A new sub-directory **must** be added to the glob.

### Tests

`tests/Makefile` builds tests into `tests/output/<arch>/{sim,dsp}/<library>[_hvx]/`.
- It compiles every `*.c` and `*.cpp` file in each `tests/<library>/` directory listed in its `all` target, so a new test in an existing library needs no Makefile change.
- A new library or sub-library **must** be added to both `all` targets (scalar, and HVX under `RUN_ON_HVX=1`).

### Build flags

| Target | Flags |
|---|---|
| Libraries | `-G0 -Wall -Werror`, plus `-fPIC` for shared builds |
| Tests | `-m<arch> -O2 -G0 -fPIC -fno-builtin -Wall -Werror -DBENCH_QHL`. HVX adds `-mhvx -mhvx-length=128B -DRUN_ON_HVX=1`, the simulator build adds `-DSIM_RUN=1`, and the device build adds `-DRUN_ON_ADSP`. C++ adds `-std=c++14 -fno-exceptions -fno-rtti -DGTEST_HAS_PTHREAD=0`. |

- `-G0` disables small-data (GP-relative) addressing, which shared objects loaded on the DSP require. You **must not** remove it.
- `-Wall -Werror` is mandatory. Fix warnings rather than suppressing them. If a suppression is unavoidable, scope it with `#pragma clang diagnostic push` / `pop` around the smallest possible region, and explain why in a comment.
