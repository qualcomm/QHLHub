# QHL Coding Guidelines

This document defines the naming conventions, coding style, test requirements, and build integration rules for all contributions to QHL. Following these rules consistently makes the codebase easier to read, review, and maintain.

## Table of Contents

- [Naming Conventions](#naming-conventions)
- [File Layout Conventions](#file-layout-conventions)
- [Documentation Headers](#documentation-headers)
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

All public functions follow this pattern:

```
<library>_[<output_format>_]<operation>_<input_format>
```

- `<library>` — one of `qhmath`, `qhcomplex`, `qhblas`, `qhdsp` (scalar) or `qhmath_hvx`, `qhblas_hvx`, `qhdsp_hvx` (HVX).
- `<output_format>` — optional; used only when the output type differs from the input type.
- `<operation>` — a brief description of the computation (e.g., `abs`, `sin`, `dot`, `fft`).
- `<input_format>` — format of the primary input argument.

### Format suffixes

| Suffix | Meaning |
|--------|---------|
| `f`    | Single-precision float (`float`) |
| `hf`   | Half-precision float (`__fp16`) |
| `h`    | Fixed-point / integer (commonly 16-bit, context-dependent) |
| `a`    | Array — prefix before the element-type suffix |
| `c`    | Complex number |
| `ac`   | Array of complex numbers |

**Examples:**

| Function | Reads as |
|---|---|
| `qhmath_abs_f` | qhmath — absolute value — single float input |
| `qhmath_abs_af` | qhmath — absolute value — array of floats |
| `qhblas_dot_af` | qhblas — dot product — array of floats |
| `qhdsp_fft_f` | qhdsp — FFT — float input |
| `qhmath_hvx_sin_ahf` | qhmath HVX — sine — array of half-precision floats |

### Array-variant functions

Array functions wrap scalar implementations using the `QHMATH_VECTORIZE_FUN` macro. They take:
- An input pointer
- An output pointer
- A `uint32_t size` parameter

Return `0` on success, `-1` if either pointer is `NULL` or `size` is `0`.

### Test and benchmark file names

| Artifact | Pattern |
|---|---|
| Accuracy test | `test_<operation>_<type>.cpp` |
| Benchmark | `bench_<operation>_<type>.c` |
| Compiled test binary | `test_<operation>_<type>_qhl` |
| Compiled benchmark binary | `bench_<operation>_<type>_qhl` |

---

## File Layout Conventions

1. Place new files in the appropriate directory:

```
scalar/
  src/<library>/          ← .c and .S implementation files
  tests/<library>/        ← test_*.cpp and bench_*.c files

vector/
  src/<library>_hvx/      ← HVX .c implementation files
  tests/<library>_hvx/    ← HVX test and benchmark files
```
2. Update the headers for the respective libraries with the function prototype of your new kernel.
   Scalar - qhl/scalar/inc/<library_name>/<library_name>.h
   Vector - qhl/vector/inc/<library_name>/<library_name>.h

Use the exact library subdirectory (`qhmath`, `qhcomplex`, `qhdsp`, 'qhmath_hvx', qhblas_hvx' etc). Do not create new subdirectories without prior discussion.

---

## Documentation Headers

Every `.c`, `.S`, and `.cpp` file must begin with a Doxygen-style file header:

```c
/**=============================================================================
@file
    <filename>

@brief
    <One-sentence description of what the file implements.>

    Function prototype:
    <return_type> <function_name>(<parameter_list>);

    Reference C code:
    <pseudocode or brief algorithmic description>

Copyright (c) Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/
```

Individual functions do not need separate Doxygen blocks; the file header is sufficient for single-function files.

---

---

## Hexagon Assembly Guidelines

- **File extension:** `.S` (uppercase). The build system globs `*.S`.
- **Alignment:** Use `.p2align 2` before each function and `.p2align 4,,15` for hot paths.
- **Symbol declarations:** Every function must have `.global` and `.type` (set to `@function`).
- **Size directive:** End every function with `.size <name>, .-<name>`.
- **Calling convention:** Follow the Hexagon ABI. `r0`–`r3` are argument/return registers; `r16`–`r27` are callee-saved.
- **Packet syntax:** Use `{...}` instruction packets where parallelism is beneficial.
- **No magic constants in comments:** Do not re-state what the instruction does; comment only non-obvious choices.

Minimal correct skeleton:

```asm
    .p2align 2
    .p2align 4,,15
    .global qhmath_example_f
    .type   qhmath_example_f, @function

qhmath_example_f:
{
    // ... implementation ...
    jumpr r31
}
    .size qhmath_example_f, .-qhmath_example_f
```

---

## HVX Implementation Guidelines

- Use HVX intrinsics from the Hexagon SDK (`<hexagon_protos.h>`, `<hvx_hexagon_protos.h>`).
- Target **v68 and above** unless the PR explicitly states a narrower architecture requirement.
- Prefer `HVX_Vector` (128-byte) and `HVX_VectorPair` (256-byte) types for SIMD operations.
- Align input/output pointers to a 128-byte boundary where possible. Document alignment assumptions in the file header.
- Handle the tail (non-multiple-of-vector-length) elements in a scalar fallback loop.
- The function signature for array HVX functions mirrors the scalar convention: `(input_ptr, output_ptr, size)`.

---

## Public Header Conventions

- All public types and function declarations go in the library header under `scalar/inc/<library>/` or `vector/inc/<library>_hvx/`.
- Group declarations under `@defgroup` Doxygen blocks matching the existing header structure.
- Use `extern "C"` guards so headers are usable from C++ tests:
  ```c
  #ifdef __cplusplus
  extern "C" {
  #endif
  // declarations
  #ifdef __cplusplus
  }
  #endif
  ```
- Declare array-type aliases (`float_a8_t`, `int16_a8_t`) for 8-byte-aligned parameters where the function requires aligned inputs.

---

## Test Requirements

### Accuracy tests (`test_*.cpp`)

Written in **C++ using Google Test**.

**Required test cases for scalar floating-point functions:**

| Category | Examples |
|---|---|
| Normal positive values | `1.0f`, `100.0f`, `0.5f` |
| Normal negative values | `-1.0f`, `-100.0f` |
| Zero | `0.0f`, `-0.0f` |
| Boundary values | values near domain limits of the function |
| IEEE special values | `NAN`, `INFINITY`, `-INFINITY` |

**Required test cases for array functions:**

| Category |
|---|
| Normal input array |
| `NULL` input pointer → expect return `-1` |
| `NULL` output pointer → expect return `-1` |
| `size == 0` → expect return `-1` |

**Assertion guidelines:**
- Use `EXPECT_FLOAT_EQ` for exact IEEE matches.
- Use `EXPECT_NEAR` with an appropriate ULP-based tolerance for transcendental functions.
- For `NAN` outputs use `EXPECT_TRUE(std::isnan(result))`.
- For `INFINITY` outputs use `EXPECT_TRUE(std::isinf(result))` and check the sign separately.

### Benchmark tests (`bench_*.c`) (Optional)

Written in **C** using the QHL benchmark macros from `scalar/tests/inc/qhmath_test.h`.

Minimum requirements:
- Define at least one input range via `range_float_t ranges[] = { {lo, hi}, ... }`.
- Use `BENCH_TFUN_F1` (single-argument) or `BENCH_TFUN_F2` (two-argument) macros.
- Report results in **cycles per call (CPC)**.
- Optionally compare against a reference library (`BENCH_OPENLIBM`, `BENCH_MUSL`, etc.) using `#ifdef` guards.

---

## Kernel Registry

Every kernel must have an entry in `scripts/dictionary_kernels.py`. The CI uses this file to discover which tests to run when files change.

Entry format:

```python
'qhmath_<name>_<type>': {
    'lib': 'qhmath',           # which library owns this kernel
    'scalar': {
        'accuracy':  'test_<name>_<type>_qhl',   # test binary name (no extension)
        'benchmark': 'bench_<name>_<type>_qhl',  # benchmark binary name
    },
    'vector': {
        'accuracy':  None,   # or test binary name if HVX test exists
        'benchmark': None,   # or benchmark binary name if HVX benchmark exists
    },
},
```

If only a scalar implementation exists, set `vector.accuracy` and `vector.benchmark` to `None`. Do not omit the `vector` key entirely.

---

## Build System Integration

The CMake build system automatically picks up new source files via glob patterns:

```cmake
file(GLOB qhmath_SRCS src/qhmath/*.S src/qhmath/*.c)
```

You do **not** need to edit `CMakeLists.txt` to add a new `.c` or `.S` file — just place it in the correct directory.

**What you may need to add** if your kernel introduces a new library or a new test binary target:
- A new `add_executable` call in the tests `CMakeLists.txt` for your test and benchmark.
- A `target_link_libraries` call linking against the library under test.

Follow the pattern of existing test targets in `scalar/tests/CMakeLists.txt` or `vector/tests/CMakeLists.txt`.

### Build flags

All targets are built with:

```
-G0 -Wall -Werror
```

`-G0` disables Hexagon small-data optimizations (GP-relative addressing) for library code. Do not remove this flag.
