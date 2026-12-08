# qhl_test_sin_af - ported from qhl/tests/qhmath/test_sin_af.cpp.
# Exercises qhmath_hvx_sin_af on the DSP against the qhmath scalar
# reference and reports a failure count via fastrpc.
qhl_add_fastrpc_sample(qhl_test_sin_af QHL_LIBS qhmath_hvx qhmath)
