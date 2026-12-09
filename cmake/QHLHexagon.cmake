# QHLHexagon.cmake - LLVM/clang build of the Qualcomm Hexagon Libraries.
#
# Cross-compile with `--target=hexagon`, assemble with the same clang
# driver, and link with `ld.lld`.  No Hexagon SDK, no hexagon_fun.cmake.
#
# Builds static archives by default.  Pass -DQHL_SHARED=ON to build
# shared libraries instead.

if(NOT CMAKE_C_COMPILER_ID STREQUAL "Clang")
  message(FATAL_ERROR
    "Clang is required for the Hexagon build "
    "(CMAKE_C_COMPILER=${CMAKE_C_COMPILER}, id=${CMAKE_C_COMPILER_ID}). "
    "Re-run: cmake -DCMAKE_C_COMPILER=clang -B build")
endif()

# Hexagon arch - v68 is the lowest supported by QHL HVX sources.
set(QHL_HEXAGON_ARCH "v68" CACHE STRING "Hexagon sub-architecture (v68, v73, v75, v79, ...)")

# Parse the numeric arch for STRGREATER_EQUAL comparisons below.
string(REGEX REPLACE "^v" "" QHL_HEXAGON_ARCH_NUM "${QHL_HEXAGON_ARCH}")

option(QHL_SHARED "Build shared libraries instead of static archives" OFF)

# There is no Hexagon sysroot on a typical Debian host, so we smuggle in
# the host multiarch libc headers for stdint.h/stddef.h and friends.
# hexagon-shim/ provides replacements for the handful of host headers
# whose aarch64 forms collide with Hexagon (bits/wordsize.h, math.h).
if(CMAKE_HOST_SYSTEM_PROCESSOR STREQUAL "aarch64")
  set(QHL_HOST_MULTIARCH_INCLUDE "/usr/include/aarch64-linux-gnu")
elseif(CMAKE_HOST_SYSTEM_PROCESSOR STREQUAL "x86_64")
  set(QHL_HOST_MULTIARCH_INCLUDE "/usr/include/x86_64-linux-gnu")
else()
  set(QHL_HOST_MULTIARCH_INCLUDE "/usr/include")
endif()

# Common compile options for every Hexagon translation unit.
set(QHL_HEXAGON_SHIM_DIR "${CMAKE_SOURCE_DIR}/hexagon-shim")

if(QHL_PICOLIBC_INCLUDE)
  # Picolibc provides a complete Hexagon-targeted C library.  Use its
  # headers exclusively and drop the host-glibc hack.  hexagon-shim is
  # still needed for hexagon_cache.h (not in picolibc).
  set(QHL_HEXAGON_COMMON_COPTS
    --target=hexagon
    -m${QHL_HEXAGON_ARCH}
    -G0
    -O2
    -Wall
    -Wno-unused-function
    -Wno-implicit-function-declaration
    -I${QHL_HEXAGON_SHIM_DIR}
    -isystem${QHL_PICOLIBC_INCLUDE})
else()
  set(QHL_HEXAGON_COMMON_COPTS
    --target=hexagon
    -m${QHL_HEXAGON_ARCH}
    -G0
    -O2
    -Wall
    -Wno-unused-function
    # Host stdlib.h doesn't pull in memalign() on some targets; the real
    # symbol is resolved at load time.  Keep the warning but don't fail
    # the build on it.
    -Wno-implicit-function-declaration
    # Shim must precede the host multiarch headers.
    -I${QHL_HEXAGON_SHIM_DIR}
    -I/usr/include
    -I${QHL_HOST_MULTIARCH_INCLUDE})
endif()

# qhl_add_hexagon_library(NAME SOURCES... [HVX] [INCLUDES dirs...])
#
# Adds a Hexagon static/shared library compiled with the LLVM toolchain.
# HVX enables -mhvx (and -mhvx-length=128B) for the vector libraries.
function(qhl_add_hexagon_library NAME)
  cmake_parse_arguments(ARG "HVX" "" "INCLUDES;SOURCES" ${ARGN})

  if(NOT ARG_SOURCES)
    set(ARG_SOURCES ${ARG_UNPARSED_ARGUMENTS})
  endif()

  if(QHL_SHARED)
    add_library(${NAME} SHARED ${ARG_SOURCES})
    set_target_properties(${NAME} PROPERTIES POSITION_INDEPENDENT_CODE ON)
  else()
    add_library(${NAME} STATIC ${ARG_SOURCES})
  endif()

  set_target_properties(${NAME} PROPERTIES
    C_STANDARD 11
    LINKER_LANGUAGE C)

  target_include_directories(${NAME} PRIVATE ${ARG_INCLUDES})

  target_compile_options(${NAME} PRIVATE ${QHL_HEXAGON_COMMON_COPTS})
  if(ARG_HVX)
    target_compile_options(${NAME} PRIVATE -mhvx -mhvx-length=128B)
  endif()

  if(QHL_SHARED)
    target_link_options(${NAME} PRIVATE
      --target=hexagon
      -m${QHL_HEXAGON_ARCH}
      -fuse-ld=lld
      -shared
      -nostartfiles -nodefaultlibs
      "LINKER:-soname,lib${NAME}.so")
  endif()

  # QHL_HEXAGON_ARCH-conditional tweaks mirrored from the original
  # vector/CMakeLists.txt.  v79+ software pipeliner + qfloat quirks.
  if(ARG_HVX AND QHL_HEXAGON_ARCH_NUM GREATER_EQUAL 79)
    foreach(src IN LISTS ARG_SOURCES)
      if(src MATCHES ".*(af\\.c|ahf\\.c|\\.S)$")
        set_source_files_properties(${src} PROPERTIES
          COMPILE_FLAGS "-mllvm -hexagon-qfloat-mode=lossy")
      endif()
      if(src MATCHES ".*/(qhmath_hvx_(sqrt|inv)_aqf32|qhblas_hvx_(qf32_vector_dot|forward_substitution|back_substitution|matrix_sym_rank_k_update)_aqf32)\\.c$")
        set_source_files_properties(${src} PROPERTIES
          COMPILE_FLAGS "-mllvm -enable-pipeliner=false")
      endif()
      if(src MATCHES ".*/qhmath_hvx_aqf16_convert_ahf\\.c$")
        set_source_files_properties(${src} PROPERTIES COMPILE_FLAGS "")
      endif()
    endforeach()
  endif()
endfunction()
