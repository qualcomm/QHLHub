# qhl_test_qhblas - all qhl/tests/qhblas/*.cpp ported to plain C via
# samples/qhl_test_qhblas/port.py and bundled into one fastrpc skel.
#
# Scalar flavor (RUN_ON_HVX=0); HVX variants would need qhblas_hvx and
# a parallel port.  qhblas internally uses qhmath/qhcomplex scalars, so
# link all three.

qhl_add_fastrpc_sample(qhl_test_qhblas QHL_LIBS qhblas qhmath qhcomplex)

# port.py is run at configure time; output lives in the build tree.
set(_gen "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(GLOB _upstream_cpp CONFIGURE_DEPENDS
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhblas/test_*.cpp")
execute_process(
	COMMAND python3 "${CMAKE_CURRENT_SOURCE_DIR}/port.py" "${_gen}"
	RESULT_VARIABLE _port_rc)
if(NOT _port_rc EQUAL 0)
	message(FATAL_ERROR "qhl_test_qhblas port.py failed (rc=${_port_rc})")
endif()
file(GLOB _ported_tests "${_gen}/test_*.c")

target_sources(qhl_test_qhblas_skel PRIVATE ${_ported_tests})

target_include_directories(qhl_test_qhblas_skel PRIVATE
	"${_gen}"
	"${CMAKE_SOURCE_DIR}/samples/inc")

target_compile_definitions(qhl_test_qhblas_skel PRIVATE RUN_ON_HVX=0)

if(QHL_PICOLIBC_LIB)
  target_compile_definitions(qhl_test_qhblas_skel PRIVATE QHL_USE_LIBM=1)
endif()

target_compile_options(qhl_test_qhblas_skel PRIVATE
	-Wno-unused-variable
	-Wno-unused-but-set-variable
	-Wno-unused-function
	-Wno-sign-compare
	-Wno-macro-redefined)

# As with qhl_test_qhmath, a handful of reference oracles share
# function names across test TUs.  Let the linker pick one.
target_link_options(qhl_test_qhblas_skel PRIVATE
	"LINKER:--allow-multiple-definition")
