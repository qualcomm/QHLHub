# QHL Examples

This directory contains fully annotated reference templates for implementing new QHL kernels. These examples demonstrate best practices for scalar C, Hexagon assembly, HVX vectorized implementations,
and their corresponding accuracy tests.

## Files

| File | Purpose |
|---|---|
| [`qhmath_example_af.S`](qhmath_example_af.S) | Annotated Hexagon assembly implementation template of the same function |
| [`qhmath_hvx_example_af.c`](qhmath_hvx_example_af.c) | Annotated HVX (vector) implementation template for Hexagon v68+ |
| [`test_example_af.cpp`](test_example_af.cpp) | Annotated Google Test accuracy test template|

## How to use these templates

1. Pick the template(s) that match what you want to implement:
   - Hexagon assembly → `qhmath_example_af.S`
   - HVX vectorized function → `qhmath_hvx_example_af.c`
2. Copy the template to the correct source directory:
   ```
   scalar/src/<library>/<your_function_name>.c
   scalar/src/<library>/<your_function_name>.S
   vector/src/<library>_hvx/<your_function_name>.c
   ```
3. Copy the test templates to the correct test directory:
   ```
   scalar/tests/<library>/test_<name>_<type>.cpp
   ```
4. Replace all occurrences of the example function name (e.g., `qhmath_example_f`) with your actual function name
5. Replace the example implementation with your own logic
6. Register your kernel in `scripts/dictionary_kernels.py` — see [contribution](../CONTRIBUTING.md##adding-a-new-kernel) for the exact format
7. Declare the function in the appropriate public header under:
   - `scalar/inc/<library>/`
   - `vector/inc/<library>_hvx/`
   Follow the structure described in [guidelines](../GUIDELINES.md)

7. Run the tests to verify correctness before opening a pull request

For the full contribution workflow and coding rules, see [contributions](../CONTRIBUTING.md) and [guidelines](../GUIDELINES.md).


## Tips

- Always follow [guidelines](../GUIDELINES.md) for naming, coding style, and test requirements
- Use existing kernels in the repository as additional reference implementations
- Start with the scalar implementation before adding assembly or HVX optimizations
