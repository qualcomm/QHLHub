# qhl_test_qhmath - all qhl/tests/qhmath/*.cpp ported to plain C via
# samples/qhl_test_qhmath/port.py and bundled into one fastrpc skel.
#
# Builds the scalar flavor (RUN_ON_HVX=0) because 120 of 125 test files
# short-circuit under RUN_ON_HVX=1.  An HVX variant can be added later
# using the same pattern + qhmath_hvx.

qhl_add_fastrpc_sample(qhl_test_qhmath QHL_LIBS qhmath)

# port.py is run at configure time; its output lands in the build tree
# so the repo keeps only the upstream qhl/tests/qhmath/*.cpp sources.
# Reconfigure to regenerate after editing an upstream .cpp (the glob of
# inputs below only catches add/remove, not content edits).
set(_gen "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(GLOB _upstream_cpp CONFIGURE_DEPENDS
	"${CMAKE_SOURCE_DIR}/qhl/tests/qhmath/test_*.cpp")
execute_process(
	COMMAND python3 "${CMAKE_CURRENT_SOURCE_DIR}/port.py" "${_gen}"
	RESULT_VARIABLE _port_rc)
if(NOT _port_rc EQUAL 0)
	message(FATAL_ERROR "qhl_test_qhmath port.py failed (rc=${_port_rc})")
endif()
file(GLOB _ported_tests "${_gen}/test_*.c")

target_sources(qhl_test_qhmath_skel PRIVATE ${_ported_tests})

target_include_directories(qhl_test_qhmath_skel PRIVATE
	"${_gen}"
	"${CMAKE_SOURCE_DIR}/samples/inc")

# The tests reference RUN_ON_HVX in preprocessor conditionals.  Pin to
# scalar for this sample.
target_compile_definitions(qhl_test_qhmath_skel PRIVATE RUN_ON_HVX=0)

# When picolibc is linked, route the test reference math through real
# libm via qhl_test_math.h's QHL_USE_LIBM path.
if(QHL_PICOLIBC_LIB)
  target_compile_definitions(qhl_test_qhmath_skel PRIVATE QHL_USE_LIBM=1)
endif()

# A few ported files emit warnings but nothing load-bearing; keep them
# non-fatal so the full suite links.
target_compile_options(qhl_test_qhmath_skel PRIVATE
	-Wno-unused-variable
	-Wno-unused-but-set-variable
	-Wno-unused-function
	-Wno-sign-compare)

# A handful of the original test files define helper functions like
# `qhl_aqf16_convert_ab_ref` non-static; the same name appears in more
# than one test TU, producing duplicate-symbol errors when bundled.
# The implementations are reference oracles that should be equivalent,
# so letting the linker pick one is harmless for the prototype.
target_link_options(qhl_test_qhmath_skel PRIVATE
	"LINKER:--allow-multiple-definition")
