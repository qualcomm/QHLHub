# qhl_smoke - end-to-end fastrpc sample that invokes qhmath_hvx_sin_af
# on the DSP and compares the output against glibc sinf() on the host.
qhl_add_fastrpc_sample(qhl_smoke QHL_LIBS qhmath_hvx)
