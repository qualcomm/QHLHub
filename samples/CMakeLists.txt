include(QHLFastRPC)
if(NOT QHL_FASTRPC_AVAILABLE)
  return()
endif()

add_subdirectory(qhl_smoke)
