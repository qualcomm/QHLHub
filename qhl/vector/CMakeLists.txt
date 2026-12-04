#################################################
# Qualcomm Hexagon Math Library
#################################################

# Sets the minimum version of CMake required to build your native library.
# This ensures that a certain set of CMake features is available to
# your build.
cmake_minimum_required(VERSION 3.16.5)
project(qhl_hvx VERSION 1.0 DESCRIPTION "Qualcomm Hexagon Libraries for HVX" LANGUAGES C)

if(HEXAGON_SDK_ROOT)
    include(${HEXAGON_SDK_ROOT}/build/cmake/hexagon_fun.cmake)
else()
    include(${HEXAGON_CMAKE_ROOT}/hexagon_fun.cmake)
endif()
set(ignoreVar ${DEPENDENCIES}${V}${BUILD_NAME})

option(QHL_HVX_STATIC_LIB "Build static library" ON)

if(QHL_HVX_STATIC_LIB)
        set(CMAKE_C_CREATE_STATIC_LIBRARY
        "${CMAKE_AR} -rcs <TARGET> <LINK_FLAGS> <OBJECTS> "
        "<CMAKE_RANLIB> <TARGET> ")
        set(CMAKE_POSITION_INDEPENDENT_CODE ON)
else()
        set(CMAKE_C_CREATE_SHARED_LIBRARY
        "${CMAKE_C_COMPILER} <LANGUAGE_COMPILE_FLAGS> <LINK_FLAGS> <SONAME_FLAG><TARGET_SONAME> -o <TARGET> <OBJECTS> <LINK_LIBRARIES>")

        # Set PIC Compile Flag
        set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()

set(incs
    ${CMAKE_CURRENT_SOURCE_DIR}/../scalar/inc/qhmath
    ${CMAKE_CURRENT_SOURCE_DIR}/../scalar/inc/qhcomplex
    ${CMAKE_CURRENT_SOURCE_DIR}/inc/qhmath_hvx
    ${CMAKE_CURRENT_SOURCE_DIR}/inc/qhblas_hvx
    ${CMAKE_CURRENT_SOURCE_DIR}/inc/qhdsp_hvx
    ${CMAKE_CURRENT_SOURCE_DIR}/inc/qhcomplex_hvx
    ${CMAKE_CURRENT_SOURCE_DIR}/inc/internal
    )

include_directories(
    ${incs}
)

set(QHL_LIBS
        qhmath_hvx
        qhblas_hvx
        qhdsp_hvx
        qhcomplex_hvx
   )

if(${HEXAGON_ARCH} MATCHES v68)
        file(GLOB qhmath_hvx_SRCS CONFIGURE_DEPENDS src/qhmath_hvx/*.c src/qhmath_hvx/xqf/*.c)
        file(GLOB qhblas_hvx_SRCS CONFIGURE_DEPENDS src/qhblas_hvx/*.c src/qhblas_hvx/xqf/*.c)
        file(GLOB qhdsp_hvx_SRCS CONFIGURE_DEPENDS src/qhdsp_hvx/image_processing/*.c  src/qhdsp_hvx/lms/*.c src/qhdsp_hvx/lms/xqf/*.c src/qhdsp_hvx/fft/*.c src/qhdsp_hvx/fft/xqf/*.c src/qhdsp_hvx/fft/*.S src/qhdsp_hvx/filters/*.c src/qhdsp_hvx/filters/xqf/*.c src/qhdsp_hvx/sparse_convolution/*.c src/qhdsp_hvx/decimation/*.c src/qhdsp_hvx/interpolation/*.c)
        file(GLOB qhcomplex_hvx_SRCS CONFIGURE_DEPENDS src/qhcomplex_hvx/*.c)
else()
        file(GLOB qhmath_hvx_SRCS CONFIGURE_DEPENDS src/qhmath_hvx/*.c src/qhmath_hvx/xqf/*.c)
        list(FILTER qhmath_hvx_SRCS EXCLUDE REGEX "_vf.c$")
        list(FILTER qhmath_hvx_SRCS EXCLUDE REGEX "_vhf.c$")
        list(FILTER qhmath_hvx_SRCS EXCLUDE REGEX "_vsf.c$")
        file(GLOB qhblas_hvx_SRCS CONFIGURE_DEPENDS src/qhblas_hvx/*.c src/qhblas_hvx/xqf/*.c)
        list(FILTER qhblas_hvx_SRCS EXCLUDE REGEX "_vf.c$")
        list(FILTER qhblas_hvx_SRCS EXCLUDE REGEX "_vhf.c$")
        file(GLOB qhdsp_hvx_SRCS CONFIGURE_DEPENDS src/qhdsp_hvx/image_processing/*.c  src/qhdsp_hvx/lms/*.c src/qhdsp_hvx/lms/xqf/*.c src/qhdsp_hvx/fft/*.c src/qhdsp_hvx/fft/xqf/*.c src/qhdsp_hvx/fft/*.S src/qhdsp_hvx/filters/*.c src/qhdsp_hvx/filters/xqf/*.c src/qhdsp_hvx/sparse_convolution/*.c src/qhdsp_hvx/decimation/*.c src/qhdsp_hvx/interpolation/*.c)
        list(FILTER qhdsp_hvx_SRCS EXCLUDE REGEX "_vf.c$")
        list(FILTER qhdsp_hvx_SRCS EXCLUDE REGEX "_vhf.c$")
        file(GLOB qhcomplex_hvx_SRCS CONFIGURE_DEPENDS src/qhcomplex_hvx/*.c)
endif()

if(${HEXAGON_ARCH} STRGREATER_EQUAL v79)
    foreach( lib ${QHL_LIBS} )
        foreach(file IN LISTS ${lib}_SRCS)
            if(file MATCHES ".*(af\\.c|ahf\\.c|\\.S)$")
                set_source_files_properties(${file} PROPERTIES COMPILE_FLAGS "-mllvm -hexagon-qfloat-mode=lossy")
            endif()
            # Work around for a v79+ software pipeliner issue that causes incorrect results.
            if(file MATCHES ".*/(qhmath_hvx_(sqrt|inv)_aqf32|qhblas_hvx_(qf32_vector_dot|forward_substitution|back_substitution|matrix_sym_rank_k_update)_aqf32)\\.c$")
                set_source_files_properties(${file} PROPERTIES COMPILE_FLAGS "-mllvm -enable-pipeliner=false")
            endif()
            # Preserve the original qf16 value by disabling lossy qfloat conversion.
            if(file MATCHES ".*/qhmath_hvx_aqf16_convert_ahf\\.c$")
                set_source_files_properties(${file} PROPERTIES COMPILE_FLAGS "")
            endif()
        endforeach()
    endforeach()
endif()

# Build libraries
# For each lib in the list...
foreach( lib ${QHL_LIBS} )
        # declare the target...
        if(QHL_HVX_STATIC_LIB)
            add_library( ${lib} STATIC ${${lib}_SRCS} )
        else()
            add_library( ${lib} SHARED ${${lib}_SRCS} )
            target_link_libraries( ${lib} PUBLIC -shared -lhexagon)
        endif()
endforeach()

file(COPY ${HEXAGON_LIB_DIR}/${HEXAGON_ARCH}/G0/pic/libc++abi.so.1 DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
file(COPY ${HEXAGON_LIB_DIR}/${HEXAGON_ARCH}/G0/pic/libc++.so.1 DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
file(COPY ${HEXAGON_LIB_DIR}/${HEXAGON_ARCH}/G0/pic/libc++abi.so.1.0 DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
file(COPY ${HEXAGON_LIB_DIR}/${HEXAGON_ARCH}/G0/pic/libc++.so.1.0 DESTINATION ${CMAKE_CURRENT_BINARY_DIR})


# Copy binaries from ship to CMAKE_CURRENT_BINARY_DIR folder
copy_binaries(${QHL_LIBS})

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