#################################################
# Qualcomm Hexagon Math Library
#################################################

# Sets the minimum version of CMake required to build your native library.
# This ensures that a certain set of CMake features is available to
# your build.
cmake_minimum_required(VERSION 3.16.5)
project(qhl VERSION 1.0 DESCRIPTION "Qualcomm Hexagon Libraries" LANGUAGES ASM C)
enable_language(ASM)

if(HEXAGON_SDK_ROOT)
    include(${HEXAGON_SDK_ROOT}/build/cmake/hexagon_fun.cmake)
else()
    include(${HEXAGON_CMAKE_ROOT}/hexagon_fun.cmake)
endif()
set(ignoreVar ${DEPENDENCIES}${V}${BUILD_NAME})

option(QHL_STATIC_LIB "Build static library" ON)

add_compile_options(-G0 -Wall -Werror)

if(QHL_STATIC_LIB)
	set(CMAKE_C_CREATE_STATIC_LIBRARY
	  "${CMAKE_AR} -rcs <TARGET> <LINK_FLAGS> <OBJECTS> "
	  "<CMAKE_RANLIB> <TARGET> ")
	set(CMAKE_ASM_CREATE_STATIC_LIBRARY ${CMAKE_C_CREATE_STATIC_LIBRARY})
else()
	set(CMAKE_C_CREATE_SHARED_LIBRARY
  "${CMAKE_C_COMPILER} <LANGUAGE_COMPILE_FLAGS> <LINK_FLAGS> <SONAME_FLAG><TARGET_SONAME> -o <TARGET> <OBJECTS> <LINK_LIBRARIES>")
	set(CMAKE_ASM_CREATE_SHARED_LIBRARY ${CMAKE_C_CREATE_SHARED_LIBRARY})

	# Set PIC Compile Flag
	add_compile_options(-fPIC)
endif()

set(incs
    ${CMAKE_CURRENT_SOURCE_DIR}/inc/qhmath
    ${CMAKE_CURRENT_SOURCE_DIR}/inc/qhcomplex
    ${CMAKE_CURRENT_SOURCE_DIR}/inc/qhblas
    ${CMAKE_CURRENT_SOURCE_DIR}/inc/qhdsp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/internal
    )

include_directories(
    ${incs}
)

set(QHL_LIBS
	qhmath
	qhcomplex
	qhblas
	qhdsp
   )

file(GLOB qhmath_SRCS CONFIGURE_DEPENDS src/qhmath/*.S src/qhmath/*.c)
file(GLOB qhcomplex_SRCS CONFIGURE_DEPENDS src/qhcomplex/*.S src/qhcomplex/*.c)
file(GLOB qhblas_SRCS CONFIGURE_DEPENDS src/qhblas/*.S src/qhblas/*.c)
file(GLOB qhdsp_SRCS CONFIGURE_DEPENDS src/qhdsp/decimation/*.c src/qhdsp/fft/*.S src/qhdsp/fft/*.c src/qhdsp/filters/*.S src/qhdsp/interpolation/*.c src/qhdsp/error_correction/*.c)

# Build libraries
# For each lib in the list...
foreach( lib ${QHL_LIBS} )
	# declare the target...
	if(QHL_STATIC_LIB)
		add_library( ${lib} STATIC ${${lib}_SRCS} )
	else()
		add_library( ${lib} SHARED ${${lib}_SRCS} )
		target_link_libraries( ${lib} PUBLIC -shared -lhexagon)
	endif()
endforeach()

# Copy binaries from ship to CMAKE_CURRENT_BINARY_DIR folder
copy_binaries(${QHL_LIBS})

file(COPY ${HEXAGON_LIB_DIR}/${HEXAGON_ARCH}/G0/pic/libc++abi.so.1 DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
file(COPY ${HEXAGON_LIB_DIR}/${HEXAGON_ARCH}/G0/pic/libc++.so.1 DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
file(COPY ${HEXAGON_LIB_DIR}/${HEXAGON_ARCH}/G0/pic/libc++abi.so.1.0 DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
file(COPY ${HEXAGON_LIB_DIR}/${HEXAGON_ARCH}/G0/pic/libc++.so.1.0 DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

install(TARGETS ${QHL_LIBS} DESTINATION ./lib)
# vim: set noet fenc=utf-8 ff=unix ft=cmake :


if(CMAKE_HOST_WIN32)
	set(dll qurt_model.dll)
	if(CMAKE_HOST_SYSTEM_PROCESSOR MATCHES "ARM64")
		set(osamString ${RTOS_DIR}/debugger/Win_arm64/${dll})
	else()
		set(osamString ${RTOS_DIR}/debugger/Win/${dll})
	endif()
else()
	set(osamString ${RTOS_DIR}/debugger/lnx64/qurt_model.so)
endif()
file(WRITE "${CMAKE_BINARY_DIR}/osam.cfg" "${osamString}\n")

if(CMAKE_HOST_WIN32)
	set(q6ssLine1
		"${HEXAGON_ISS_DIR}/qtimer.dll --csr_base=0xFC900000 --irq_p=3 --freq=19200000 --cnttid=1")
	set(q6ssLine2
		"${HEXAGON_ISS_DIR}/l2vic.dll 32 0xFC910000")
else()
	set(q6ssLine1
		"${HEXAGON_ISS_DIR}/qtimer.so --csr_base=0xFC900000 --irq_p=3 --freq=19200000 --cnttid=1")
	set(q6ssLine2
		"${HEXAGON_ISS_DIR}/l2vic.so 32 0xFC910000")
endif()
file(WRITE "${CMAKE_BINARY_DIR}/q6ss.cfg" "${q6ssLine1}\n${q6ssLine2}\n")


