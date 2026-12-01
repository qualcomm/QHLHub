# Contributing to QHL

Thank you for your interest in contributing to QHL (Qualcomm Hexagon Libraries). This document describes the end-to-end workflow for submitting a new kernel, a bug fix, a performance improvement, or a documentation change.

Read [GUIDELINES.md](GUIDELINES.md) before you start. It defines the naming, coding, test, and registry rules that reviewers and CI enforce. This document tells you *what to do, in order*. GUIDELINES.md tells you *the rules each step must satisfy*.

## Table of Contents

- [Types of Contributions](#types-of-contributions)
- [Prerequisites](#prerequisites)
- [Repository Layout](#repository-layout)
- [Development Workflow](#development-workflow)
- [Adding a New Kernel](#adding-a-new-kernel)
- [Adding a New Library or Sub-library](#adding-a-new-library-or-sub-library)
- [Running Tests Locally](#running-tests-locally)
- [Submitting a Pull Request](#submitting-a-pull-request)
- [CI/CD Pipeline](#cicd-pipeline)
- [Getting Help](#getting-help)

---

## Types of Contributions

| Type | Description | Required tests |
|---|---|---|
| **New kernel** | A new math, BLAS, complex, or DSP function (scalar and/or HVX) | Accuracy test + benchmark |
| **Bug fix** | Incorrect output, overflow, or edge-case handling in an existing kernel | An accuracy test that fails before the fix and passes after it |
| **Performance improvement** | Assembly rewrite, better HVX variant, multithreading support | Existing accuracy tests pass, plus before/after benchmark numbers |
| **Test improvement** | More coverage, new edge cases, a fixed reference comparison | The improved test itself |
| **Documentation** | Typos, clarifications, usage examples | None |

---

## Prerequisites

1. Install Hexagon SDK 6.7.0.0 or later, with its bundled Hexagon tools.
2. Set up the SDK environment in every new shell:
   ```bash
   # Windows (cmd / PowerShell)
   %HEXAGON_SDK_ROOT%\setup_sdk_env.cmd
   # Linux
   source $HEXAGON_SDK_ROOT/setup_sdk_env.source
   ```
   This sets `HEXAGON_SDK_ROOT`, `DEFAULT_HEXAGON_TOOLS_ROOT`, and `DEFAULT_TOOLS_VARIANT`. The build and test scripts require all three.
3. Clone this repository to `$HEXAGON_SDK_ROOT/libs/qhl`, in place of the copy bundled with the SDK. The build and test scripts find the sources through `$HEXAGON_SDK_ROOT/libs/qhl`, so a checkout anywhere else builds and tests the bundled copy instead of yours.
   ```bash
   mv $HEXAGON_SDK_ROOT/libs/qhl $HEXAGON_SDK_ROOT/libs/qhl.bundled   # keep the original
   git clone <your-fork-url> $HEXAGON_SDK_ROOT/libs/qhl
   git -C $HEXAGON_SDK_ROOT/libs/qhl remote add upstream <qhl-repo-url>
   ```
   <!-- TODO(maintainers): fill in the repository URL. -->
4. Install Python 3.8 or later.
5. For on-target testing only: a device that `adb devices` lists, with a signed or unsigned PD available on the CDSP.

---

## Repository Layout

```
qhl/                                   ← repository root, at $HEXAGON_SDK_ROOT/libs/qhl
  scalar/
    inc/<library>/<library>.h          ← public scalar headers
    src/<library>/                     ← scalar .c / .S implementations
    hexagon_ReleaseG_<tools>_<arch>/   ← library build output (generated)
  vector/
    inc/<library>_hvx/<library>_hvx.h  ← public HVX headers
    src/<library>_hvx/                 ← HVX .c implementations
    hexagon_ReleaseG_<tools>_<arch>/   ← library build output (generated)
  tests/
    <library>/                         ← accuracy + benchmark sources, shared by scalar and HVX
    common/{scalar,vector}/            ← shared test helpers
    inc/{scalar,vector}/               ← test headers and benchmark macros
    pch.h                              ← precompiled header for all .cpp tests
    Makefile                           ← builds every test binary
    output/<arch>/{sim,dsp}/<library>[_hvx]/   ← test binaries (generated)
    run_tests_dsp.py / run_tests_dsp_hvx.py    ← scalar / HVX runners
  scripts/
    run_tests.py                       ← entry point: builds and runs tests
    dictionary_kernels.py              ← kernel registry
    verify_test_cases.py               ← registry check used by CI
  examples/                            ← annotated templates
```

Scalar and HVX kernels share **one** test source file under `tests/<library>/`. For the HVX build, the same file is compiled with `-DRUN_ON_HVX=1`.

`<library>` is one of `qhmath`, `qhblas`, `qhcomplex`, or `qhdsp/<sub-library>`. The `qhdsp` sub-libraries are `decimation`, `error_correction`, `fft`, `filters`, `image_processing`, `interpolation`, `lms`, and `sparse_convolution`.

---

## Development Workflow

Create a dedicated branch with a descriptive name for each development task:

```bash
git checkout -b add-qhmath-sin-ah     # new kernel
git checkout -b fix-qhblas-norm-af    # bug fix
git checkout -b perf-qhmath-hvx-exp   # performance improvement
```

Keep each pull request to one logical change: one kernel family, one bug, or one optimization.

---

## Adding a New Kernel

The following steps demonstrate the kernel development workflow using `qhmath_foo_af` and its HVX variant, `qhmath_hvx_foo_af`, as examples.

#### 1. Pick the target library

| Function type | Scalar library | HVX library |
|---|---|---|
| Math (trig, exp, log, rounding, conversion) | `qhmath` | `qhmath_hvx` |
| Complex arithmetic | `qhcomplex` | `qhcomplex_hvx` |
| Linear algebra (vector/matrix ops) | `qhblas` | `qhblas_hvx` |
| DSP (FFT, filters, decimation, LMS, image processing, ...) | `qhdsp` | `qhdsp_hvx` |

#### 2. Choose the function name

Follow the pattern in [GUIDELINES.md](GUIDELINES.md#naming-conventions):

```
<library>[_hvx]_[<output_format>_]<operation>_<input_format>
```

Examples from the current headers: `qhmath_sin_f`, `qhmath_abs_af`, `qhmath_hvx_sin_ahf`, `qhblas_hvx_vector_add_ab`.

Search first so you don't duplicate an existing kernel:
```bash
grep -rn "qhmath_sin_f" scalar/inc vector/inc
```

#### 3. Implement the function

Start from the closest template in [examples/](examples/), or from an existing kernel in the same library.

| Implementation | Location | Template |
|---|---|---|
| Scalar C | `scalar/src/<library>/<function_name>.c` | An existing kernel in the same library |
| Scalar assembly | `scalar/src/<library>/<function_name>.S` | [`examples/qhmath_example_af.S`](examples/qhmath_example_af.S) |
| HVX | `vector/src/<library>_hvx/<function_name>.c` | [`examples/qhmath_hvx_example_af.c`](examples/qhmath_hvx_example_af.c) |

Every new file starts with the SPDX license header. See [File Header](GUIDELINES.md#file-header).

#### 4. Declare and document the function in the public header

Add the prototype to `scalar/inc/<library>/<library>.h` or `vector/inc/<library>_hvx/<library>_hvx.h`, inside the matching Doxygen `@defgroup` block. Give it a Doxygen comment with `@brief`, `@param` and `@return`. Public API documentation lives here, not in the source file. See [Public Header Conventions](GUIDELINES.md#public-header-conventions).

#### 5. Write the accuracy test

Create `tests/<library>/test_<operation>_<type>.cpp` (for example `tests/qhmath/test_foo_af.cpp`) using Google Test. Start from [`examples/test_example_af.cpp`](examples/test_example_af.cpp).

If the kernel has both scalar and HVX variants, use one test file and select the corresponding source code variant with `#if (RUN_ON_HVX == 1)` / `#else`.

The test must cover the categories in [Test Requirements](GUIDELINES.md#test-requirements).

#### 6. Write the benchmark

Create `tests/<library>/bench_<operation>_<type>.c` by using an existing `bench_*.c` from the same library as a reference. There is no benchmark template available in `examples/`. 
Benchmarks use the macros defined in the header files under tests/inc/.

A benchmark is required for new kernels and performance related changes. If a benchmark is not applicable, such as for a configuration-only helper, document the justification in the PR and register the benchmark as `None` (Step 7).

#### 7. Register the kernel

Add an entry to [`scripts/dictionary_kernels.py`](scripts/dictionary_kernels.py), at its alphabetical position. The key uses the `qhl_` prefix, **not** the library name:

```python
'qhl_foo_af': {'lib': 'qhmath',
               'accuracy': 'test_foo_af_qhl',
               'benchmark': 'bench_foo_af_qhl'},
```

- One entry covers both the scalar and the HVX variant.
- Only name test binaries whose source file you have actually added. Use `None` for a test that doesn't exist.

The full rules are in [Kernel Registry](GUIDELINES.md#kernel-registry).

#### 8. Build and verify locally

`run_tests.py` builds the QHL libraries, googletest, and the test binaries it needs before running them. With `--test`, it builds only the selected library or kernel.

Run from `scripts/`:
```bash
python run_tests.py --arch v75 --sim --test qhl_foo_af              # scalar accuracy
python run_tests.py --arch v75 --sim --test qhl_foo_af --hvx        # HVX accuracy
python run_tests.py --arch v75 --test qhl_foo_af --benchmark  # scalar benchmark
```

> **New source file not picked up?** The library CMake files collect sources with `file(GLOB ...)` when CMake configures, so a new `.c`/`.S` file isn't seen by an existing build directory. Delete `scalar/hexagon_ReleaseG_<tools>_<arch>/` (or the `vector/` one) and run again. `--clean` does **not** do this; it cleans only `tests/output/`.

---

## Adding a New Library or Sub-library

Proceed with this change only after it has been discussed and agreed upon in the relevant issue. In addition to creating the required `src/`, `inc/`, and `tests/` directories, ensure that all the following configurations are updated. Missing any of these updates may result in the library building successfully without its associated tests being executed.

| File | What to update |
|---|---|
| `scalar/CMakeLists.txt` / `vector/CMakeLists.txt` | `QHL_LIBS`, the include directories, and the `file(GLOB ...)` source list. The `qhdsp` glob names each sub-directory explicitly. |
| `tests/Makefile` | A `compile SRC_FF=<library>` line in both `all` targets (scalar, and HVX under `RUN_ON_HVX=1`) |
| `tests/run_tests_dsp.py` / `tests/run_tests_dsp_hvx.py` | `check_libs`, `run_all`, `run_accuracy_tests_on_simulator`, `run_benchmark_tests_on_simulator` |
| `scripts/verify_test_cases.py` | `VALID_PATH_PATTERNS` and `LIB_MAPPING` |
| `scripts/dictionary_kernels.py` | Entries with the new `lib` value |

---

## Running Tests Locally

Run commands from `scripts/`. Logs and reports go to `test_results/` under the current directory:

- `report-tests-simulator.txt` and `report-tests-dsp.txt`
- `failed_tests` and `failed_tests_hvx`

```bash
# All scalar accuracy tests on the simulator
python run_tests.py --arch v75 --sim

# All HVX accuracy tests on the simulator
python run_tests.py --arch v75 --sim --hvx

# All benchmarks on the simulator
python run_tests.py --arch v75 --sim --benchmark

# Run all accuracy tests for the mentioned library on simulator
python run_tests.py --arch v75 --sim --test qhmath 
python run_tests.py --arch v75 --sim --test qhdsp/fft

# One kernel (use the kernel name, e.g. qhl_abs_af, not qhmath_abs_af)
python run_tests.py --arch v75 --sim --test qhl_abs_af

# On a device over adb (omit --sim). Add --LE for Linux Embedded targets.
python run_tests.py --arch v75 --test qhl_abs_af

# Multithreaded benchmark on a device
python run_tests.py --arch v75 --benchmark --test qhl_abs_af --thread 4

# Clean the test build (all archs) before building
python run_tests.py --arch v75 --sim --clean
```

| Option | Meaning |
|---|---|
| `--arch {v68,v69,v73,v75,v79,v81,v85}` | Target DSP architecture (required). `v85` is accepted, but SDK 6.7.0.0 doesn't ship its runtime files, so it won't run yet. |
| `--sim` | Run on `hexagon-sim` instead of a device |
| `--hvx` | Build and run the HVX variants |
| `--test <key\|library>` | Run one kernel (registry key) or one library, and build only that |
| `--benchmark` | Run benchmarks instead of accuracy tests |
| `--thread N` | Worker-pool thread count for benchmarks (device only) |
| `--LE` | The device runs Linux Embedded instead of Android |
| `--clean` | Delete `tests/output/` (every arch) before building. Doesn't touch the library builds. |

`--domain` and `--unsigned-pd` are optional arguments. By default, tests run on domain 3 (CDSP) with unsigned PD.

**What each sweep skips:**
- HVX simulator sweeps skip a fixed list of large matrix and FFT tests. The HVX accuracy sweep also skips `qhdsp/fft` and `qhdsp/lms`, because they take too long on the simulator. Run those individually with `--test`, or on a device.
- With `--thread` greater than 1, kernels that don't support multithreading print "Multithreading not supported" and are skipped.
- No full sweep includes every library (for example `qhdsp/sparse_convolution`). Run libraries you changed explicitly with `--test <library>`.

> **Check the logs, not only the exit code.** Full sweeps and device runs can currently exit 0 even when tests failed.
> - On the simulator, look at `test_results/failed_tests*` and the `FAILED` lines.
> - On a device, every test must print `received return value of 0`. A line `Error: Main on Hexagon DSP returned <n>` means the test failed.

Run `python run_tests.py --help` for the authoritative option list.

---

## Submitting a Pull Request

1. **Before** you request review, rebase onto the latest `main`:
   ```bash
   git fetch upstream
   git rebase upstream/main
   git push --force-with-lease
   ```
   Once review has started, don't rewrite history; push follow-up commits instead. If `main` moves on and causes conflicts, merge `upstream/main` into your branch, or ask the reviewer before rebasing.

2. Check that your tests are registered by running the same check CI runs. `verify_test_cases.py` reads a file that lists changed paths, one per line, each starting with `qhl/` (for example `qhl/tests/qhmath/test_abs_af.cpp`). It must be run from `scripts/`. From the repository root:
   ```bash
   git diff --name-only --relative upstream/main... | sed 's#^#qhl/#' > scripts/modified_files.txt
   cd scripts
   python verify_test_cases.py modified_files.txt
   ```
   For every changed `test_*`/`bench_*` file, it checks that:
   - the file is in a known `tests/<library>/` directory
   - a `qhl_<rest>` entry exists with the right `lib`
   - the entry names the right binary

   It writes the affected libraries to `test_config.json`.

   It does **not** check kernel sources or headers. It currently exits with an error when no test file changed, so mention this in the PR if your change touches only a kernel source.

3. Push your branch and open a pull request against `main`.

4. In the PR description, include:
   - The function(s) added or changed
   - The architectures tested, and whether on the simulator, a device, or both
   - Accuracy results: the maximum error in ULP or absolute terms, and the tolerance used
   - Benchmark results in cycles per call or per element, with before/after numbers for performance changes
   - Known limitations, alignment requirements, or deviations from the reference implementation

### PR checklist

- [ ] Function name follows the [naming convention](GUIDELINES.md#naming-conventions)
- [ ] Every new file starts with the SPDX [file header](GUIDELINES.md#file-header)
- [ ] Prototype and Doxygen comment added to the correct public header, inside the right `@defgroup`
- [ ] Tests are in `tests/<library>/`, not `scalar/tests/` or `vector/tests/`
- [ ] Kernel registered in `scripts/dictionary_kernels.py` with the `qhl_` key prefix; every name in the entry has a source file
- [ ] `verify_test_cases.py` passes for the changed files
- [ ] Accuracy test covers every applicable category in [Test Requirements](GUIDELINES.md#test-requirements)
- [ ] Benchmark is present, or the PR explains why not
- [ ] Builds cleanly with `-Wall -Werror`
- [ ] Tests pass on the simulator for at least one supported architecture, confirmed in the logs and not only by the exit code
- [ ] HVX kernels: tests pass with sizes that aren't a multiple of the vector length, and with unaligned buffers
- [ ] Device results included, if you have access to hardware

---

## CI/CD Pipeline

<!-- TODO(maintainers): confirm the workflow path, the SDK version CI uses, and how CI handles PRs where verify_test_cases.py finds no changed test files. The workflow file is not part of the SDK tree, and the previous text said SDK 6.5.0.0. -->

Every pull request triggers the GitHub Actions workflow `.github/workflows/qhl-ci.yml`, which:

1. Sets up the Hexagon SDK on Ubuntu 22.04.
2. Runs `scripts/verify_test_cases.py` on the changed files. This checks that changed tests are registered, and finds the affected libraries (`test_config.json`).
3. Builds the affected libraries and runs their accuracy and benchmark tests on the v81 Hexagon simulator.
4. Uploads the test logs from `test_results/` as build artifacts.

Only libraries with changed test files are tested. CI fails if a changed `test_*`/`bench_*` file has no matching registry entry, or if any test fails.

CI doesn't run on hardware. Device results in the PR description help reviewers, especially for performance changes.

---

## Getting Help

- Open a [GitHub issue](https://github.com/qualcomm/qhl/issues) for bugs, questions, or feature requests. <!-- TODO(maintainers): confirm the repository URL. -->
- Use an issue to discuss new libraries, new directories, or API changes **before** you write the code.
- For Hexagon ISA or HVX intrinsics questions, see the Hexagon SDK documentation in `$HEXAGON_SDK_ROOT/docs` and the [Hexagon SDK page](https://developer.qualcomm.com/software/hexagon-dsp-sdk).
