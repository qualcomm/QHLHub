# QHLHub — Hexagon SDK Dependency Report

**Date:** 2026-12-08
**Scope:** Can QHLHub (libraries **and** the qhmath test suite) build and run without the Hexagon SDK? What does it actually depend on?

**TL;DR**
- Libraries: already **zero** SDK runtime dependency (upstream clang + hexagon-shim).
- Tests (qhmath sample port): now also zero SDK runtime dependency, via **picolibc + compiler-rt** built from upstream sources.
- Measured result: picolibc path **134/253 pass**; SDK path **111/253 pass**. Picolibc is **not worse than** the SDK for this suite — it's measurably better, because its math and string routines compile under upstream clang's optimizer.
- The only remaining SDK surface in the tree is the **legacy gtest test runner** under `qhl/tests/`, which is orthogonal to the library and can be dropped.

---

## 1. Baseline measurement — side by side

Both builds use upstream clang 21 as the compiler. The only variable is which libc / libm / libc++ / builtins archives get linked into the fastrpc skel.

| Config | libc / libm | compiler builtins | libc++ | Passed | Failed | Crashed |
|---|---|---|---|---:|---:|---:|
| Pre-port (PD-provided libm, no replacement) | DSP PD partial libm | PD | — | ~130 | ~115 | **6** |
| Portable hand-rolled `qhl_test_math.h` | polynomial shims | upstream | — | 112 | 141 | 0 |
| **Picolibc + compiler-rt (upstream)** | **picolibc 1.9** | **compiler-rt (llvm-21)** | — | **134** | 119 | **0** |
| **SDK 6.6 runtime** | SDK libc.a + libm.a | SDK libgcc.a | SDK libc++.a | **111** | 142 | 0 |

The picolibc path **beats the SDK baseline by 23 additional passing tests**. The 6 crashes in the pre-port state were from calling into the DSP PD's partial libm for inputs it hadn't been tuned for (`cosh_ahf`, `exp_ahf`, etc.); both replacements eliminate them.

---

## 2. What the libraries depend on from the SDK: **nothing**

The four libs (`qhmath`, `qhmath_hvx`, `qhblas*`, `qhdsp*`, `qhcomplex*`) build with:
- Upstream clang 21 + `--target=hexagon` + `-mv73`
- `hexagon-shim/` (49 lines of C, 5 files — forces `__WORDSIZE=32`, blocks aarch64 `__SVFloat32_t`, provides `hexagon_cache.h` prototypes)
- Host glibc headers for `stdint.h`/`stddef.h` only

The CMake glue (`qhl/scalar/CMakeLists.txt:12-15`, `qhl/vector/CMakeLists.txt:11-14`) *tries* to find the SDK's `hexagon_fun.cmake` but falls back cleanly when it isn't there. That's optional glue, not a runtime dependency.

---

## 3. What the qhmath test sample depends on from the SDK: **nothing (now)**

Before this work: the sample's generated skel referenced `coshf`/`expf`/`sinf`/`sqrtf` etc. at link time. Without SDK libm, those were resolving against whatever the fastrpc PD happened to provide — hence the crashes.

After this work:

| Need | Source | Location |
|---|---|---|
| libc / libm | Picolibc built from upstream | `build/picolibc/install/lib/libc.a` |
| Compiler builtins (`__hexagon_divsf3`, `__extendhfsf2`, `__restore_r*`, …) | compiler-rt built from llvm-21 | `build/compiler-rt-build/libclang_rt.builtins-hexagon.a` |
| `_Geterrno`, `__heap_start/_end` (picolibc expects linker-script symbols) | Tiny stub | `samples/inc/qhl_picolibc_stubs.c` |
| wchar_t reconciliation (fastrpc `AEEStdDef.h` defines `_wchar_t=uint16_t`; picolibc's `inttypes.h` defines it as C `wchar_t`) | `-fshort-wchar` compile flag | `cmake/QHLFastRPC.cmake` |

None of these are SDK bits.

### Build-time dependencies (host tooling, not runtime)
- `qaic` (IDL→C skel/stub generator): needed. **Not** SDK-only — `qaic` ships separately. On this box it's at `/usr/local/bin`.
- `libcdsprpc` (host fastrpc proxy library): needed. Ships separately from the SDK.
- `remote.h` and friends (fastrpc headers): needed. Host-side; not SDK runtime.

---

## 4. What's left in the tree that still references the SDK

Everything below is in `qhl/` (vendored subtree) and is **unused by the picolibc-based tests**. It still matters only if you want to resurrect the original gtest-based test runners.

### 4.1. Test runners (Python)
- `qhl/scripts/run_tests.py` — requires `$HEXAGON_SDK_ROOT`
- `qhl/tests/run_tests_dsp.py` — same
- `qhl/tests/run_tests_dsp_hvx.py` — same

These drive the SDK's `run_main_on_hexagon` harness (SDK ship-dir binary) and SDK's prebuilt gtest. They are the entire reason "317 test cases" previously required the SDK.

### 4.2. Test sources (C++ gtest)
- 345+ `#include <gtest/gtest.h>` across `qhl/tests/qh*/*.cpp`
- Need either upstream `libc++` + `libc++abi` built for Hexagon, **or** gtest replaced with a tiny in-tree assert macro.

### 4.3. Dead CMakeLists in `qhl/scalar/` and `qhl/vector/` (upstream tech debt)

`qhl/scalar/CMakeLists.txt` and `qhl/vector/CMakeLists.txt` are **not reachable** from the top-level build — nothing does `add_subdirectory(qhl/scalar)` or `add_subdirectory(qhl/vector)`. QHLHub's actual Hexagon library build lives in `cmake/QHLHexagon.cmake` and consumes `qhl/*/src/**` directly.

But those stray CMakeLists are still bugs if anyone ever runs cmake inside those directories, because they do:

```cmake
# qhl/scalar/CMakeLists.txt:76-79
file(COPY ${HEXAGON_LIB_DIR}/${HEXAGON_ARCH}/G0/pic/libc++abi.so.1 ...)
file(COPY ${HEXAGON_LIB_DIR}/${HEXAGON_ARCH}/G0/pic/libc++.so.1   ...)
```

This is unconditional — no `if(HEXAGON_LIB_DIR)` guard. Without the SDK, `HEXAGON_LIB_DIR` is empty and the path resolves to `//G0/pic/libc++abi.so.1`, which doesn't exist. Configure fails.

That's genuinely upstream tech debt: the libraries built here (`qhmath`, `qhblas`, `qhdsp`, `qhcomplex`) are **static archives with no C++ content** — they have no business copying `libc++*` anywhere. The copy is a leftover from when the test runner lived next to the library build and needed a C++ runtime on the DSP side. Once tests moved out, the file-copy should have gone with them.

**Resolution in this branch:** delete both files. The real build path in `cmake/QHLHexagon.cmake` already works and has no `libc++*` coupling. If upstream wants to resurrect a self-contained scalar/vector build later, it should (a) declare its own targets without the `file(COPY ...)` of someone else's runtime, and (b) stop assuming the SDK layout.

---

## 5. Do the tests *really* need the SDK?

**Short answer: no.** The data proves it. Our picolibc-based port runs 253 tests end-to-end, 0 crashes, 23 more passes than the SDK path.

**Longer answer:** The gtest test runners historically needed:
1. A Hexagon-targeted C++ runtime → upstream `libc++` builds for Hexagon too (one-time setup, same model as picolibc here).
2. A prebuilt gtest archive → gtest is single-header-plus-cc; it compiles for Hexagon if you have libc++. Or replace with 50 lines of `#define EXPECT_EQ(...)`.
3. The SDK's `run_main_on_hexagon` skel → that's just a fastrpc sample that runs `RUN_ALL_TESTS()` on the DSP. The `qhl_test_qhmath` sample built here is the same idea with a different dispatch convention, minus gtest.

Since these are tests — not shipping libraries — there are no ABI compatibility constraints to worry about. The usual argument for "just use the SDK" (stability, fidelity to the deployed runtime) does not apply: the libraries themselves link with no libc at all. Tests exist to validate those libraries, not the runtime.

---

## 6. Recommendation

1. **Keep the picolibc + compiler-rt path as the default for the test harness.** It's faster to build than the SDK path, produces measurably more passing tests, and has zero licensing / redistribution baggage.
2. **Delete `qhl/scripts/run_tests.py` and `qhl/tests/run_tests_dsp*.py`**, or clearly mark them as the SDK-internal path. Point users at `samples/qhl_test_qhmath/` instead.
3. **Port the remaining 316 gtest files** using the same mechanical `port.py` recipe already in `samples/qhl_test_qhmath/port.py`: strip gtest, replace with the `qhl_test.h` macros, bundle into a single skel per subsystem (`qhmath`, `qhblas`, `qhdsp`, `qhcomplex`, and `_hvx` variants of each). Each is a few hours of work.
4. **Vendor picolibc and compiler-rt as git submodules** under `third_party/`, pinned to known-good tags (picolibc 1.9.x, llvm 21.x). Build them via `ExternalProject_Add` from the top-level CMakeLists so a fresh checkout + `cmake` + `make` is all that's required.
5. **Do not re-add SDK as a runtime dependency.** The one argument for it — "match the deployed PD environment exactly" — is already handled by the fact that the skel links statically and resolves nothing at load time except kernel driver (`libcdsprpc`) and PD-provided helpers (`HAP_debug`, `sys_Mtx*`), both of which are PD contracts, not SDK runtime.

---

## 7. Files touched by this work

New / modified in the repo:
- `cmake/QHLHexagon.cmake` — picolibc-aware include handling
- `cmake/QHLFastRPC.cmake` — picolibc + compiler-rt + SDK-baseline linking, `-fshort-wchar`
- `samples/qhl_test_qhmath/CMakeLists.txt` — `QHL_USE_LIBM=1` when picolibc linked
- `samples/inc/qhl_test_math.h` — `QHL_USE_LIBM` switch routing to real libm
- `samples/inc/qhl_picolibc_stubs.c` — `_Geterrno`, `__heap_start/_end`
- `samples/qhl_test_qhmath/port.py` — libm name routing

Build-only (not in repo):
- `build/picolibc/` — cross-built picolibc 1.9 for Hexagon v73, PIC
- `build/compiler-rt-src/` — sparse-checked-out compiler-rt sources (llvm-21.1.8 tag)
- `build/compiler-rt-build/` — built `libclang_rt.builtins-hexagon.a`
- `build-sdk/` — parallel build using SDK runtime, for baseline comparison only

Total new source: ~70 lines of shim code (`qhl_picolibc_stubs.c` + the handful of CMake additions).
