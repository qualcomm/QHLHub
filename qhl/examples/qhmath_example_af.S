/**=============================================================================
@file
    kernel_asm.S

@brief
    Template for a Hexagon assembly implementation of a new qhmath function.
    Assembly is used when the C compiler cannot produce optimal code — e.g.,
    for functions that exploit Hexagon-specific instructions or VLIW packets.

    Function prototype:
    float qhmath_example_f(float x);

    Reference C code:
    return x * x;  // example: square of a float (sfmpy r0, r0)

Copyright (c) Qualcomm Technologies, Inc.
All Rights Reserved. Confidential and Proprietary - Qualcomm Technologies, Inc.
=============================================================================**/

    // -----------------------------------------------------------------------
    // STEP 1: Alignment directives.
    //   .p2align 2  ensures 4-byte (word) alignment.
    //   .p2align 4,,15  pads up to 16 bytes only if the gap is <= 15 bytes,
    //                   which aligns the function start to a cache line when
    //                   it is close to one already.
    // -----------------------------------------------------------------------
    .p2align 2
    .p2align 4,,15

    // -----------------------------------------------------------------------
    // STEP 2: Symbol declarations.
    //   .global makes the symbol visible to the linker (public API).
    //   .type <name>, @function informs the assembler and debuggers that
    //   this symbol is a function (not a data object).
    // -----------------------------------------------------------------------
    .global qhmath_example_f
    .type   qhmath_example_f, @function

    // -----------------------------------------------------------------------
    // STEP 3: Implementation.
    //
    //   Hexagon calling convention:
    //     - r0-r3  : argument registers (also used for return values)
    //     - r4-r7  : additional argument registers
    //     - r16-r27: callee-saved (must be preserved across calls)
    //     - r28    : scratch
    //     - r31    : link register (return address)
    //
    //   Use instruction packets { ... } to exploit VLIW parallelism.
    //   Refer to the Hexagon ISA Reference Manual for instruction details.
    // -----------------------------------------------------------------------
qhmath_example_f:
    {
        // Replace this with your actual computation.
        // This example computes x*x for a single-precision float in r0.
        r0 = sfmpy(r0, r0)    // r0 = r0 * r0 (single-precision multiply)
        jumpr r31             // return
    }
    // -----------------------------------------------------------------------
    // STEP 4: Size directive.
    //   Required. Tells the linker the extent of the function symbol.
    //   The expression  .-qhmath_example_f  evaluates to the number of bytes
    //   from the function start to the current position.
    // -----------------------------------------------------------------------
    .size qhmath_example_f, .-qhmath_example_f
