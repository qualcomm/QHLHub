include(QHLFastRPC)
if(NOT QHL_FASTRPC_AVAILABLE)
  return()
endif()

add_subdirectory(qhl_smoke)
add_subdirectory(qhl_test_sin_af)
add_subdirectory(qhl_test_qhmath)
add_subdirectory(qhl_test_qhcomplex)
