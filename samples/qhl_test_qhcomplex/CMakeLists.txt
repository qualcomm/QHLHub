# qhl_test_qhcomplex - all qhl/tests/qhcomplex/*.cpp ported to plain C
# via samples/qhl_test_qhcomplex/port.py and bundled into one fastrpc skel.
#
# Scalar flavor only (RUN_ON_HVX=0); every ported file short-circuits
# the HVX path.

qhl_add_fastrpc_sample(qhl_test_qhcomplex QHL_LIBS qhcomplex qhmath)

# port.py is run at configure time; output lives in the build tree.
set(_gen "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(GLOB _upstream_cpp CONFIGURE_DEPENDS
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhcomplex/test_*.cpp")
execute_process(
	COMMAND python3 "${CMAKE_CURRENT_SOURCE_DIR}/port.py" "${_gen}"
	RESULT_VARIABLE _port_rc)
if(NOT _port_rc EQUAL 0)
	message(FATAL_ERROR "qhl_test_qhcomplex port.py failed (rc=${_port_rc})")
endif()
file(GLOB _ported_tests "${_gen}/test_*.c")

target_sources(qhl_test_qhcomplex_skel PRIVATE ${_ported_tests})

target_include_directories(qhl_test_qhcomplex_skel PRIVATE
	"${_gen}"
	"${CMAKE_SOURCE_DIR}/samples/inc")

target_compile_definitions(qhl_test_qhcomplex_skel PRIVATE RUN_ON_HVX=0)

# When picolibc is linked, route the scalar test reference math through
# real libm via qhl_test_math.h's QHL_USE_LIBM path.  Complex libm
# entries (cexpf, csinf, ...) come straight from picolibc regardless.
if(QHL_PICOLIBC_LIB)
  target_compile_definitions(qhl_test_qhcomplex_skel PRIVATE QHL_USE_LIBM=1)
endif()

target_compile_options(qhl_test_qhcomplex_skel PRIVATE
	-Wno-unused-variable
	-Wno-unused-but-set-variable
	-Wno-unused-function
	-Wno-sign-compare
	# qhcomplex.h and picolibc's <complex.h> each define _Complex_I.
	-Wno-macro-redefined)
