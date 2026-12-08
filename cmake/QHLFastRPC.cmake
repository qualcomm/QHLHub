# QHLFastRPC.cmake - helper for building QHL fastrpc samples.
#
# Each sample is a trio:
#   NAME.idl               - IDL interface
#   NAME_imp.c             - DSP-side implementation (links against QHL)
#   NAME_test.c            - host-side test program
#
# qaic generates NAME.h, NAME_skel.c, NAME_stub.c; from those three plus
# the hand-written files we produce:
#   libNAME_skel.so        - runs on the DSP (Hexagon target)
#   libNAME_stub.so        - host proxy
#   NAME_test              - host executable linked against the stub

find_program(QAIC_EXECUTABLE qaic)
find_library(CDSPRPC_LIBRARY cdsprpc HINTS /usr/local/lib)
find_path(FASTRPC_INCLUDE_DIR remote.h
          HINTS /usr/local/include/fastrpc /usr/include/fastrpc)

if(NOT QAIC_EXECUTABLE OR NOT CDSPRPC_LIBRARY OR NOT FASTRPC_INCLUDE_DIR)
  set(QHL_FASTRPC_AVAILABLE OFF)
  message(STATUS
    "qaic / libcdsprpc / fastrpc headers not found - fastrpc samples disabled")
  return()
endif()

set(QHL_FASTRPC_AVAILABLE ON)

set(QHL_SAMPLE_IDL_INCLUDES
  -I "${CMAKE_SOURCE_DIR}/samples/inc"
  -I "${FASTRPC_INCLUDE_DIR}")

# qhl_add_fastrpc_sample(NAME [QHL_LIBS libs...])
#
# QHL_LIBS lists QHL CMake targets (qhmath_hvx, qhdsp, ...) the skel
# links against.  Headers and the hexagon-shim come along for free.
function(qhl_add_fastrpc_sample NAME)
  cmake_parse_arguments(ARG "" "" "QHL_LIBS" ${ARGN})

  set(_src "${CMAKE_CURRENT_SOURCE_DIR}")
  set(_bin "${CMAKE_CURRENT_BINARY_DIR}")
  set(_idl "${_src}/${NAME}.idl")

  set(_gen_skel   "${_bin}/${NAME}_skel.c")
  set(_gen_stub   "${_bin}/${NAME}_stub.c")
  set(_gen_header "${_bin}/${NAME}.h")

  add_custom_command(
    OUTPUT  ${_gen_skel} ${_gen_stub} ${_gen_header}
    COMMAND ${QAIC_EXECUTABLE} ${QHL_SAMPLE_IDL_INCLUDES}
                               -o "${_bin}" "${_idl}"
    DEPENDS ${_idl}
    COMMENT "qaic ${NAME}.idl"
    VERBATIM)

  # ------------------------------------------------------------
  # skel - Hexagon DSP shared library
  # ------------------------------------------------------------
  set(_skel_extra_srcs)
  if(QHL_PICOLIBC_LIB)
    list(APPEND _skel_extra_srcs
      "${CMAKE_SOURCE_DIR}/samples/inc/qhl_picolibc_stubs.c")
  endif()

  add_library(${NAME}_skel SHARED
              ${_gen_skel}
              "${_src}/${NAME}_imp.c"
              ${_skel_extra_srcs})

  set_target_properties(${NAME}_skel PROPERTIES
    OUTPUT_NAME               "${NAME}_skel"
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD                11)

  target_include_directories(${NAME}_skel PRIVATE
    "${_bin}"
    "${CMAKE_SOURCE_DIR}/hexagon-shim"
    "${FASTRPC_INCLUDE_DIR}"
    "${CMAKE_SOURCE_DIR}/samples/inc")

  # Pick up the Hexagon include paths exported by the QHL targets.
  foreach(_qhl_lib IN LISTS ARG_QHL_LIBS)
    get_target_property(_incs ${_qhl_lib} INCLUDE_DIRECTORIES)
    if(_incs)
      target_include_directories(${NAME}_skel PRIVATE ${_incs})
    endif()
  endforeach()

  # Reuse the Hexagon compile options the libraries were built with so
  # the ABI matches.
  target_compile_options(${NAME}_skel PRIVATE ${QHL_HEXAGON_COMMON_COPTS} -mhvx)

  target_link_options(${NAME}_skel PRIVATE
    --target=hexagon
    -m${QHL_HEXAGON_ARCH}
    -fuse-ld=lld
    -shared
    -nostartfiles -nodefaultlibs
    "LINKER:-z,separate-loadable-segments"
    "LINKER:-soname,lib${NAME}_skel.so")

  target_link_libraries(${NAME}_skel PRIVATE ${ARG_QHL_LIBS})

  # SDK baseline mode: link against Hexagon SDK's prebuilt libc / libm /
  # libc++ instead of picolibc.  For A/B comparison only; not for release.
  if(QHL_SDK_RUNTIME_DIR)
    target_link_libraries(${NAME}_skel PRIVATE
      "LINKER:--start-group"
      "${QHL_SDK_RUNTIME_DIR}/libc.a"
      "${QHL_SDK_RUNTIME_DIR}/libm.a"
      "${QHL_SDK_RUNTIME_DIR}/libc_eh.a"
      "${QHL_SDK_RUNTIME_DIR}/libc++.a"
      "${QHL_SDK_RUNTIME_DIR}/libc++abi.a"
      "${QHL_SDK_RUNTIME_DIR}/libhexagon.a"
      "${QHL_SDK_RUNTIME_DIR}/libgcc.a"
      "LINKER:--end-group")
    if(QHL_SDK_INCLUDE_DIR)
      target_include_directories(${NAME}_skel BEFORE PRIVATE
        "${QHL_SDK_INCLUDE_DIR}")
    endif()
  endif()

  # Pull in picolibc's libc.a (which also contains libm) for math/string
  # routines the DSP PD doesn't provide reliably.  Static link only — no
  # shared picolibc.
  if(QHL_PICOLIBC_LIB)
    # Order matters: picolibc may reference compiler-rt builtins, and
    # compiler-rt may reference picolibc internals (memcpy etc).
    # Group them so the linker resolves cross-references in one pass.
    if(QHL_COMPILER_RT_LIB)
      target_link_libraries(${NAME}_skel PRIVATE
        "LINKER:--start-group"
        "${QHL_PICOLIBC_LIB}"
        "${QHL_COMPILER_RT_LIB}"
        "LINKER:--end-group")
    else()
      target_link_libraries(${NAME}_skel PRIVATE "${QHL_PICOLIBC_LIB}")
    endif()
    if(QHL_PICOLIBC_INCLUDE)
      target_include_directories(${NAME}_skel BEFORE PRIVATE
        "${QHL_PICOLIBC_INCLUDE}")
    endif()
    # picolibc's inttypes.h defines `_wchar_t` as the C `wchar_t`, which
    # upstream clang maps to `int` on Hexagon.  fastrpc's AEEStdDef.h
    # defines the same name as `uint16_t` for IDL wide-string marshaling.
    # -fshort-wchar makes clang treat wchar_t as 16 bits so both typedefs
    # agree.  qhmath never computes on wchar_t, so no ABI fallout here.
    target_compile_options(${NAME}_skel PRIVATE -fshort-wchar)
  endif()

  # ------------------------------------------------------------
  # stub - host shared library
  # ------------------------------------------------------------
  add_library(${NAME}_stub SHARED ${_gen_stub})

  set_target_properties(${NAME}_stub PROPERTIES
    OUTPUT_NAME               "${NAME}_stub"
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD                11)

  target_include_directories(${NAME}_stub PRIVATE
    "${_bin}"
    "${FASTRPC_INCLUDE_DIR}"
    "${CMAKE_SOURCE_DIR}/samples/inc")

  target_compile_options(${NAME}_stub PRIVATE
    -O2 -Wall -Werror -Wno-unused-function -mno-outline-atomics)

  target_link_options(${NAME}_stub PRIVATE
    "LINKER:-soname,lib${NAME}_stub.so")

  # ------------------------------------------------------------
  # test - host executable
  # ------------------------------------------------------------
  add_executable(${NAME}_test
                 "${_src}/${NAME}_test.c"
                 "${CMAKE_SOURCE_DIR}/samples/util/util.c")

  set_target_properties(${NAME}_test PROPERTIES C_STANDARD 11)

  target_include_directories(${NAME}_test PRIVATE
    "${_bin}"
    "${FASTRPC_INCLUDE_DIR}"
    "${CMAKE_SOURCE_DIR}/samples/inc")

  target_compile_options(${NAME}_test PRIVATE
    -O2 -Wall -Werror)

  target_link_libraries(${NAME}_test PRIVATE
    ${NAME}_stub
    ${CDSPRPC_LIBRARY}
    m)

  install(TARGETS ${NAME}_skel ${NAME}_stub
          LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
  install(TARGETS ${NAME}_test
          RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endfunction()
