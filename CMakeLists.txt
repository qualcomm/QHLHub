cmake_minimum_required(VERSION 3.20)

project(QHLHub
        VERSION 1.0
        DESCRIPTION "Qualcomm Hexagon Libraries (QHL)"
        LANGUAGES C ASM)

include(GNUInstallDirs)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
include(QHLHexagon)

set(QHL_ROOT "${CMAKE_SOURCE_DIR}/qhl")

# ------------------------------------------------------------------
# Scalar include paths (shared by scalar + vector libs)
# ------------------------------------------------------------------
set(QHL_SCALAR_INCS
  ${QHL_ROOT}/scalar/inc/qhmath
  ${QHL_ROOT}/scalar/inc/qhcomplex
  ${QHL_ROOT}/scalar/inc/qhblas
  ${QHL_ROOT}/scalar/inc/qhdsp
  ${QHL_ROOT}/scalar/src/internal)

# ------------------------------------------------------------------
# Scalar libraries
# ------------------------------------------------------------------
file(GLOB qhmath_SRCS
  ${QHL_ROOT}/scalar/src/qhmath/*.S
  ${QHL_ROOT}/scalar/src/qhmath/*.c)
file(GLOB qhcomplex_SRCS
  ${QHL_ROOT}/scalar/src/qhcomplex/*.S
  ${QHL_ROOT}/scalar/src/qhcomplex/*.c)
file(GLOB qhblas_SRCS
  ${QHL_ROOT}/scalar/src/qhblas/*.S
  ${QHL_ROOT}/scalar/src/qhblas/*.c)
file(GLOB qhdsp_SRCS
  ${QHL_ROOT}/scalar/src/qhdsp/decimation/*.c
  ${QHL_ROOT}/scalar/src/qhdsp/fft/*.S
  ${QHL_ROOT}/scalar/src/qhdsp/fft/*.c
  ${QHL_ROOT}/scalar/src/qhdsp/filters/*.S
  ${QHL_ROOT}/scalar/src/qhdsp/interpolation/*.c
  ${QHL_ROOT}/scalar/src/qhdsp/error_correction/*.c)

qhl_add_hexagon_library(qhmath    SOURCES ${qhmath_SRCS}    INCLUDES ${QHL_SCALAR_INCS})
qhl_add_hexagon_library(qhcomplex SOURCES ${qhcomplex_SRCS} INCLUDES ${QHL_SCALAR_INCS})
qhl_add_hexagon_library(qhblas    SOURCES ${qhblas_SRCS}    INCLUDES ${QHL_SCALAR_INCS})
qhl_add_hexagon_library(qhdsp     SOURCES ${qhdsp_SRCS}     INCLUDES ${QHL_SCALAR_INCS})

set(QHL_SCALAR_LIBS qhmath qhcomplex qhblas qhdsp)

# ------------------------------------------------------------------
# Vector (HVX) libraries - v68 and above
# ------------------------------------------------------------------
set(QHL_VECTOR_INCS
  ${QHL_ROOT}/scalar/inc/qhmath
  ${QHL_ROOT}/scalar/inc/qhcomplex
  ${QHL_ROOT}/vector/inc/qhmath_hvx
  ${QHL_ROOT}/vector/inc/qhblas_hvx
  ${QHL_ROOT}/vector/inc/qhdsp_hvx
  ${QHL_ROOT}/vector/inc/qhcomplex_hvx
  ${QHL_ROOT}/vector/inc/internal)

file(GLOB qhmath_hvx_SRCS
  ${QHL_ROOT}/vector/src/qhmath_hvx/*.c
  ${QHL_ROOT}/vector/src/qhmath_hvx/xqf/*.c)
file(GLOB qhblas_hvx_SRCS
  ${QHL_ROOT}/vector/src/qhblas_hvx/*.c
  ${QHL_ROOT}/vector/src/qhblas_hvx/xqf/*.c)
file(GLOB qhdsp_hvx_SRCS
  ${QHL_ROOT}/vector/src/qhdsp_hvx/image_processing/*.c
  ${QHL_ROOT}/vector/src/qhdsp_hvx/lms/*.c
  ${QHL_ROOT}/vector/src/qhdsp_hvx/lms/xqf/*.c
  ${QHL_ROOT}/vector/src/qhdsp_hvx/fft/*.c
  ${QHL_ROOT}/vector/src/qhdsp_hvx/fft/xqf/*.c
  ${QHL_ROOT}/vector/src/qhdsp_hvx/fft/*.S
  ${QHL_ROOT}/vector/src/qhdsp_hvx/filters/*.c
  ${QHL_ROOT}/vector/src/qhdsp_hvx/filters/xqf/*.c
  ${QHL_ROOT}/vector/src/qhdsp_hvx/sparse_convolution/*.c
  ${QHL_ROOT}/vector/src/qhdsp_hvx/decimation/*.c
  ${QHL_ROOT}/vector/src/qhdsp_hvx/interpolation/*.c)
file(GLOB qhcomplex_hvx_SRCS
  ${QHL_ROOT}/vector/src/qhcomplex_hvx/*.c)

# The original vector/CMakeLists.txt drops _vf.c/_vhf.c/_vsf.c sources
# when building for anything below v68.  We require v68 as the floor, so
# keep every source by default - but honour the exclusion for consistency
# if the caller downgrades QHL_HEXAGON_ARCH.
if(QHL_HEXAGON_ARCH_NUM LESS 68)
  foreach(var qhmath_hvx_SRCS qhblas_hvx_SRCS qhdsp_hvx_SRCS)
    list(FILTER ${var} EXCLUDE REGEX "_vf\\.c$")
    list(FILTER ${var} EXCLUDE REGEX "_vhf\\.c$")
    list(FILTER ${var} EXCLUDE REGEX "_vsf\\.c$")
  endforeach()
endif()

qhl_add_hexagon_library(qhmath_hvx    HVX SOURCES ${qhmath_hvx_SRCS}    INCLUDES ${QHL_VECTOR_INCS})
qhl_add_hexagon_library(qhblas_hvx    HVX SOURCES ${qhblas_hvx_SRCS}    INCLUDES ${QHL_VECTOR_INCS})
qhl_add_hexagon_library(qhdsp_hvx     HVX SOURCES ${qhdsp_hvx_SRCS}     INCLUDES ${QHL_VECTOR_INCS})
qhl_add_hexagon_library(qhcomplex_hvx HVX SOURCES ${qhcomplex_hvx_SRCS} INCLUDES ${QHL_VECTOR_INCS})

set(QHL_VECTOR_LIBS qhmath_hvx qhblas_hvx qhdsp_hvx qhcomplex_hvx)

# ------------------------------------------------------------------
# Install
# ------------------------------------------------------------------
install(TARGETS ${QHL_SCALAR_LIBS} ${QHL_VECTOR_LIBS}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})

# Public headers only - skip internal/ which carries private helpers.
install(DIRECTORY ${QHL_ROOT}/scalar/inc/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/qhl
        FILES_MATCHING PATTERN "*.h"
        PATTERN "internal" EXCLUDE
        PATTERN "xqf" EXCLUDE)
install(DIRECTORY ${QHL_ROOT}/vector/inc/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/qhl
        FILES_MATCHING PATTERN "*.h"
        PATTERN "internal" EXCLUDE
        PATTERN "xqf" EXCLUDE)

# ------------------------------------------------------------------
# pkg-config
# ------------------------------------------------------------------
# Distros consume QHL through two pkg-config modules:
#   qhl       - scalar scalar/complex/BLAS/DSP libraries
#   qhl-hvx   - HVX (v68+) vector counterparts; depends on qhl
#
# The .pc files carry -I/-L flags only; consumers set --target=hexagon
# and -m<arch> themselves from their own build system.
set(QHL_PC_IN  "${CMAKE_SOURCE_DIR}/pkgconfig")
set(QHL_PC_OUT "${CMAKE_BINARY_DIR}/pkgconfig")

foreach(pc qhl qhl-hvx)
  configure_file("${QHL_PC_IN}/${pc}.pc.in" "${QHL_PC_OUT}/${pc}.pc" @ONLY)
  install(FILES "${QHL_PC_OUT}/${pc}.pc"
          DESTINATION "${CMAKE_INSTALL_LIBDIR}/pkgconfig")
endforeach()

# ------------------------------------------------------------------
# Samples (opt-in; need qaic + libcdsprpc + FastRPC headers)
# ------------------------------------------------------------------
option(QHL_BUILD_SAMPLES "Build the fastrpc sample binaries" OFF)
if(QHL_BUILD_SAMPLES)
  add_subdirectory(samples)
endif()
