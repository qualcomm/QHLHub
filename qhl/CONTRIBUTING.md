# Contributing to QHL

Thank you for your interest in contributing to QHL — Qualcomm Hexagon Libraries. This document walks you through the end-to-end workflow for submitting a new kernel, a bug fix, or a documentation improvement.

Before contributing, review [guidelines.md](GUIDELINES.md) for the complete set of coding rules, naming conventions, and test requirements.
## Table of Contents

- [Types of Contributions](#types-of-contributions)
- [Development Workflow](#development-workflow)
- [Adding a New Kernel](#adding-a-new-kernel)
- [Running Tests Locally](#running-tests-locally)
- [Submitting a Pull Request](#submitting-a-pull-request)
- [CI/CD Pipeline](#cicd-pipeline)
- [Getting Help](#getting-help)

---

## Types of Contributions

| Type | Description |
|---|---|
| **New kernel** | Add a new mathematical, BLAS, complex, or DSP function |
| **Bug fix** | Fix incorrect output, overflow, or edge-case handling in an existing kernel |
| **Performance improvement** | Replace a C implementation with Hexagon assembly or improve an HVX variant |
| **Test improvement** | Increase coverage, add edge cases, or fix a flawed reference comparison |
| **Documentation** | Fix typos, clarify usage, add usage examples |

---

## Development Workflow

Work in a descriptively-named feature branch:

```bash
git checkout -b add-qhmath-sin-h    # new kernel
git checkout -b fix-qhblas-norm-af  # bug fix
```

### Adding a New Kernel

See [guidelines.md](GUIDELINES.md) for naming rules, code style, and test requirements. For implementation references, see the fully-annotated templates in the [examples/](examples/) directory.

#### 1. Identify the target library
Select the appropriate library based on the function category:

| Function type | Scalar library | HVX library |
|---|---|---|
| Math (trig, exp, log, rounding) | `qhmath` | `qhmath_hvx` |
| Complex arithmetic | `qhcomplex` | — |
| Linear algebra | `qhblas` | `qhblas_hvx` |
| DSP (FFT, filters, decimation) | `qhdsp` | `qhdsp_hvx` |

#### 2. Define the function name


Define the function name following the naming convention described in [guidelines.md](GUIDELINES.md#naming-conventions).

```
Examples: <library>_<operation>_<input_format>
``` 
Examples: `qhmath_sin_f`, `qhblas_dot_af`.  
For complete naming rules see [naming conventions](GUIDELINES.md#naming-conventions).

#### 3. Implement the function

**Scalar assembly** Implementation (Location: `scalar/src/<library>/`):
- Create `<function_name>.S` for a Hexagon assembly implementation.
- Ensure every function symbol starts and ends with a `.size` directive

**HVX** Implementation (Location: `vector/src/<library>_hvx/`):
- Create `<function_name>.c` using HVX intrinsics from the Hexagon SDK.

Refer [`examples/kernel_asm.S`](examples/kernel_asm.S), and [`examples/kernel_hvx.c`](examples/kernel_hvx.c) for annotated templates.

#### 4. Declare the function in the public header

Add the function prototype to the appropriate header under `scalar/inc/<library>/` or `vector/inc/<library>_hvx/`.  
Follow the existing Doxygen `@defgroup` block structure in that header.

#### 5. Register the kernel in the dictionary

Add an entry to `scripts/dictionary_kernels.py`. This enables CI to associate accuracy tests and benchmark tests with the developed kernel:

```python
'qhmath_<name>_<type>': {
    'lib': 'qhmath',
    'scalar': {
        'accuracy':  'test_<name>_<type>_qhl',
        'benchmark': 'bench_<name>_<type>_qhl',
    },
    'vector': {
        'accuracy':  None,  # set to 'test_<name>_<type>_qhl' if HVX test exists
        'benchmark': None,  # set to 'bench_<name>_<type>_qhl' if HVX benchmark exists
    },
},
```

#### 6. Write an accuracy test

Create `scalar/tests/<library>/test_<name>_<type>.cpp` using Google Test.  

Tests must follow the requirements in [guidelines.md](GUIDELINES.md#test-requirements).
See [`examples/kernel_test.cpp`](examples/kernel_test.cpp) for an annotated template.

#### 7. Write a benchmark test (optional)

Create `scalar/tests/<library>/bench_<name>_<type>.c` using the QHL benchmark macros.

Follow the guidelines in [guidelines.md](GUIDELINES.md#test-requirements).

See [`examples/kernel_bench.c`](examples/kernel_bench.c) for the template.

#### 8. Build and verify locally

Build scalar libraries:
```bash
cd scalar
cmake -B build \
  -DCMAKE_TOOLCHAIN_FILE=$HEXAGON_SDK_ROOT/tools/cmake/hexagon.cmake \
  -DHEXAGON_ARCH=v68
cmake --build build
cd ..
```

Run the new kernel's tests on the simulator
```
python scripts/run_tests.py --sim --arch v68 --test <function_name>
```

---

## Running Tests Locally

```bash
# All scalar accuracy tests (v68 simulator)
python scripts/run_tests.py --sim --arch v68

# All HVX tests (v68 simulator)
python scripts/run_tests.py --sim --hvx --arch v68

# Single kernel
python scripts/run_tests.py --sim --arch v68 --test qhmath_abs_f

# Benchmarks only
python scripts/run_tests.py --sim --arch v68 --benchmark

# Specific library
python scripts/run_tests.py --sim --arch v68 --test qhmath
```

See `python scripts/run_tests.py --help` for the full option reference.

---

## Submitting a Pull Request

1. Ensure your branch is up to date with `main` before submitting a pull request:
   ```bash
   git fetch upstream
   git rebase upstream/main
   ```

2. Run the coverage checker to confirm your kernel is registered:
   ```bash
   python scripts/verify_test_cases.py
   ```

3. Push your branch and open a pull request against `main`.

4. Fill in the PR description with:
   - What function(s) you are adding or changing
   - Which architectures you tested on
   - Accuracy and benchmark results
   - Any known limitations or deviations from the reference implementation

5. Address review feedback by pushing additional commits to the same branch — do not force-push after a review has started.

### PR checklist
Ensure all applicable items are complete before requesting review:

- [ ] Function name follows the naming convention in [guidelines.md](GUIDELINES.md#naming-conventions).
- [ ] Every new source file has a Doxygen file header with copyright notice
- [ ] Function prototype added to the correct public header
- [ ] Kernel registered in `scripts/dictionary_kernels.py`
- [ ] Accuracy test covers normal values, boundary values, and IEEE special values where applicable
- [ ] Benchmark test is present
- [ ] Build succeeds with `-Wall -Werror`
- [ ] All tests pass on at least one supported architecture

---

## CI/CD Pipeline

Every pull request triggers the GitHub Actions workflow in `.github/workflows/qhl-ci.yml`, which:

1. Sets up the Hexagon SDK 6.5.0.0 on Ubuntu 22.04.
2. Runs `scripts/verify_test_cases.py` to detect which libraries are touched by the PR.
3. Builds and runs accuracy and benchmark tests on the v81 Hexagon simulator for each affected library.
4. Uploads test result logs as build artifacts.

Only libraries with changed files are tested. The coverage check fails if a new source file is not registered in `dictionary_kernels.py`.

---

## Getting Help

- Open a [GitHub issue](https://github.com/qualcomm/qhl/issues) for bugs, questions, or feature requests.
- For Hexagon ISA or HVX intrinsics questions, consult the [Hexagon SDK documentation](https://developer.qualcomm.com/software/hexagon-dsp-sdk).
