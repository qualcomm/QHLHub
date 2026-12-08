# hexagon-shim

Replacement headers for the Hexagon LLVM build when the host sysroot is
used as a stand-in for a Hexagon sysroot.

* `bits/math-vector.h` — empty. The aarch64 copy pulls in `__SVFloat32_t`
  and `__aarch64_vector_pcs__`, which do not exist on Hexagon.
* `bits/wordsize.h` — forces `__WORDSIZE=32`. The aarch64 copy pins
  `__WORDSIZE=64`, which under Hexagon ILP32 truncates `uint64_t` to
  32 bits.

This directory must come *before* `/usr/include/<multiarch>` on the
include path.
