# qhl_test_qhdsp - scalar qhl/tests/qhdsp/<subdir>/*.cpp ported to plain
# C via samples/qhl_test_qhdsp/port.py and bundled into one fastrpc skel.
#
# Scalar flavor (RUN_ON_HVX=0); HVX-only tests are skipped by port.py.
# qhdsp internally uses qhmath/qhcomplex scalars, so link all three.

qhl_add_fastrpc_sample(qhl_test_qhdsp QHL_LIBS qhdsp qhmath qhcomplex)

# port.py is run at configure time; output lives in the build tree.
set(_gen "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(GLOB _upstream_cpp CONFIGURE_DEPENDS
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhdsp/decimation/test_*.cpp"
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhdsp/error_correction/test_*.cpp"
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhdsp/fft/test_*.cpp"
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhdsp/filters/test_*.cpp"
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhdsp/interpolation/test_*.cpp")
execute_process(
	COMMAND python3 "${CMAKE_CURRENT_SOURCE_DIR}/port.py" "${_gen}"
	RESULT_VARIABLE _port_rc)
if(NOT _port_rc EQUAL 0)
	message(FATAL_ERROR "qhl_test_qhdsp port.py failed (rc=${_port_rc})")
endif()
file(GLOB _ported_tests "${_gen}/*.c")

target_sources(qhl_test_qhdsp_skel PRIVATE
	${_ported_tests}
	"${CMAKE_SOURCE_DIR}/qhl/tests/common/scalar/qhdsp_test_common.c"
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhdsp/internal/qhdsp_fft_real.c"
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhdsp/internal/qhdsp_fft_complex.c"
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhdsp/internal/qhdsp_fft_internal.c"
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhdsp/internal/qhdsp_ifft_real.c"
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhdsp/internal/qhdsp_ifft_complex.c"
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhdsp/internal/qhdsp_fir.c"
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhdsp/internal/qhdsp_iir.c")

# Per-subdir include dirs so the ported sources' `#include "test_data/..."`
# paths resolve to the appropriate subdir.  Also pull in the scalar test
# commons (qhl_common.h, qhdsp_test_common.h, qhdsp_fft_internal.h).
target_include_directories(qhl_test_qhdsp_skel PRIVATE
	"${_gen}"
	"${CMAKE_SOURCE_DIR}/samples/inc"
	"${CMAKE_SOURCE_DIR}/qhl/tests/inc/scalar"
	"${CMAKE_SOURCE_DIR}/qhl/tests/common/scalar"
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhdsp/decimation"
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhdsp/error_correction"
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhdsp/fft"
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhdsp/filters"
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhdsp/interpolation")

target_compile_definitions(qhl_test_qhdsp_skel PRIVATE RUN_ON_HVX=0)

if(QHL_PICOLIBC_LIB)
  target_compile_definitions(qhl_test_qhdsp_skel PRIVATE QHL_USE_LIBM=1)
endif()

target_compile_options(qhl_test_qhdsp_skel PRIVATE
	-Wno-unused-variable
	-Wno-unused-but-set-variable
	-Wno-unused-function
	-Wno-sign-compare
	-Wno-macro-redefined)

# Coeffs headers define arrays at file scope without `static`; including
# them from more than one TU (or sharing reference oracle names) would
# otherwise collide.  Let the linker pick one.
target_link_options(qhl_test_qhdsp_skel PRIVATE
	"LINKER:--allow-multiple-definition")
