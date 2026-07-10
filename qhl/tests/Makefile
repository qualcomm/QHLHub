ifeq ($(OS),Windows_NT)
SHELL=com.exe
else
SHELL=/bin/bash
endif

ifeq ($(V),v81)
	Q6VERSION = v81
else ifeq ($(V),v79)
	Q6VERSION = v79
else ifeq ($(V),v75)
	Q6VERSION = v75
else ifeq ($(V),v73)
	Q6VERSION = v73
else ifeq ($(V),v69)
	Q6VERSION = v69
else
	Q6VERSION = v68
endif

# Default
RUN_ON_HVX ?= 0
$(info RUN_ON_HVX = $(RUN_ON_HVX))

OUTPUT_DIR = output

ifeq ($(RUN_ON_HVX),1)
INCLUDE_ROOT_DIR = ../vector/inc
else
INCLUDE_ROOT_DIR = ../scalar/inc
endif

HEXAGON_SDK_ROOT := $(subst \,/,$(HEXAGON_SDK_ROOT))
ifeq ($(OS),Windows_NT)
	LIBS_BIN_DIR = $(HEXAGON_SDK_ROOT)/libs/qhl/scalar/hexagon_ReleaseG_$(DEFAULT_TOOLS_VARIANT)_$(Q6VERSION)
	LIBS_HVX_BIN_DIR = ../hexagon_ReleaseG_$(DEFAULT_TOOLS_VARIANT)_$(Q6VERSION)
	GTEST_BIN_DIR = $(HEXAGON_SDK_ROOT)/utils/googletest/hexagon_ReleaseG_$(DEFAULT_TOOLS_VARIANT)_$(Q6VERSION)/ship
else
	LIBS_BIN_DIR = $(HEXAGON_SDK_ROOT)/libs/qhl/scalar/hexagon_ReleaseG_$(DEFAULT_TOOLS_VARIANT)_$(Q6VERSION)
	ifeq ($(RUN_ON_HVX),1)
	LIBS_HVX_BIN_DIR = $(HEXAGON_SDK_ROOT)/libs/qhl/vector/hexagon_ReleaseG_$(DEFAULT_TOOLS_VARIANT)_$(Q6VERSION)
	endif
	GTEST_BIN_DIR = $(HEXAGON_SDK_ROOT)/utils/googletest/hexagon_ReleaseG_$(DEFAULT_TOOLS_VARIANT)_$(Q6VERSION)/ship
endif

# Source is always shared; output folder differs by RUN_ON_HVX
SRC_FF = qhmath
ifeq ($(RUN_ON_HVX),1)
# qhmath -> qhmath_hvx, qhdsp/filters -> qhdsp_hvx/filters
SRC_FF_BASE = $(firstword $(subst /, ,$(SRC_FF)))
SRC_FF_SUB  = $(patsubst $(SRC_FF_BASE)%,%,$(SRC_FF))
OUTPUT_FF   = $(SRC_FF_BASE)_hvx$(SRC_FF_SUB)
else
OUTPUT_FF = $(SRC_FF)
endif
TARGET_DIR = $(DEFAULT_HEXAGON_TOOLS_ROOT)/Tools/target/hexagon/lib/$(Q6VERSION)/G0/pic

ifeq ($(RUN_ON_HVX),1)
all : info qhl_libs qhl_hvx_libs gtest_libs
	@$(MAKE) --no-print-directory compile SRC_FF=common/vector TARGETS=$(COMMON_OBJS)
	@$(MAKE) --no-print-directory compile SRC_FF=qhmath
	@$(MAKE) --no-print-directory compile SRC_FF=qhblas
	@$(MAKE) --no-print-directory compile SRC_FF=qhdsp
	@$(MAKE) --no-print-directory compile SRC_FF=qhcomplex
	@$(MAKE) --no-print-directory compile SRC_FF=qhdsp/image_processing
	@$(MAKE) --no-print-directory compile SRC_FF=qhdsp/sparse_convolution
	@$(MAKE) --no-print-directory compile SRC_FF=qhdsp/lms
	@$(MAKE) --no-print-directory compile SRC_FF=qhdsp/fft
	@$(MAKE) --no-print-directory compile SRC_FF=qhdsp/filters
else
all : info qhl_libs gtest_libs
	@$(MAKE) --no-print-directory compile SRC_FF=common/scalar TARGETS=$(SCALAR_COMMON_OBJS)
	@$(MAKE) --no-print-directory compile SRC_FF=qhmath
	@$(MAKE) --no-print-directory compile SRC_FF=qhblas
	@$(MAKE) --no-print-directory compile SRC_FF=qhcomplex
	@$(MAKE) --no-print-directory compile SRC_FF=qhdsp
	@$(MAKE) --no-print-directory compile SRC_FF=qhdsp/internal TARGETS=$(INTERNAL_OBJS)
	@$(MAKE) --no-print-directory compile SRC_FF=qhdsp/common TARGETS=$(COMMON_OBJS)
	@$(MAKE) --no-print-directory compile SRC_FF=qhdsp/decimation
	@$(MAKE) --no-print-directory compile SRC_FF=qhdsp/interpolation
	@$(MAKE) --no-print-directory compile SRC_FF=qhdsp/filters
	@$(MAKE) --no-print-directory compile SRC_FF=qhdsp/fft
	@$(MAKE) --no-print-directory compile SRC_FF=qhdsp/error_correction
endif


CC = ${DEFAULT_HEXAGON_TOOLS_ROOT}/Tools/bin/hexagon-clang
CXX = ${DEFAULT_HEXAGON_TOOLS_ROOT}/Tools/bin/hexagon-clang++
AR = ${DEFAULT_HEXAGON_TOOLS_ROOT}/Tools/bin/hexagon-ar

QHL_HVX_DIR=$(HEXAGON_SDK_ROOT)/libs/qhl/vector
QHL_DIR=$(HEXAGON_SDK_ROOT)/libs/qhl/scalar

GTEST_DIR=$(HEXAGON_SDK_ROOT)/utils/googletest
LIBPOSIX_DIR=$(HEXAGON_SDK_ROOT)/rtos/qurt/computev$(Q6VERSION)/lib/pic

ifeq ($(RUN_ON_HVX),1)
INC_DIRS = qhmath qhcomplex qhdsp qhblas internal
INC_DIRS += qhdsp_hvx qhblas_hvx qhmath_hvx
LIBS = qhdsp qhcomplex qhblas qhmath
LIBS_HVX = qhdsp_hvx qhblas_hvx qhmath_hvx
else
INC_DIRS = qhmath qhcomplex qhdsp qhblas internal
LIBS = qhdsp qhcomplex qhblas qhmath
LIBS_HVX = qhdsp_hvx qhblas_hvx qhmath_hvx
endif

INCLUDES = $(patsubst %, -I$(INCLUDE_ROOT_DIR)/%,$(INC_DIRS))
ifeq ($(RUN_ON_HVX),1)
#STATIC_LIBS = $(patsubst %, $(LIBS_HVX_BIN_DIR)/lib%.a,$(LIBS_HVX))
#STATIC_LIBS += $(patsubst %, $(LIBS_BIN_DIR)/lib%.a,$(LIBS))
STATIC_LIBS = $(wildcard $(patsubst %, $(LIBS_HVX_BIN_DIR)/lib%.a,$(LIBS_HVX)))
STATIC_LIBS += $(wildcard $(patsubst %, $(LIBS_BIN_DIR)/lib%.a,$(LIBS)))
else
STATIC_LIBS = $(patsubst %, $(LIBS_BIN_DIR)/lib%.a,$(LIBS))
endif

# Add all GoogleTest libraries (lib*.a) from gtest_v79_ship directory
STATIC_LIBS += $(wildcard $(GTEST_BIN_DIR)/*.a)
STATIC_LIBS += $(wildcard $(LIBPOSIX_DIR)/libqurt.a)

CPLUS_LIBS_CANDIDATES := \
  $(TARGET_DIR)/libc++.so \
  $(TARGET_DIR)/libc++.so.1 \
  $(TARGET_DIR)/libc++.so.1.0 \
  $(TARGET_DIR)/libc++abi.so \
  $(TARGET_DIR)/libc++abi.so.1 \
  $(TARGET_DIR)/libc++abi.so.1.0
CPLUS_LIBS := $(wildcard $(CPLUS_LIBS_CANDIDATES))

ifeq ($(RUN_ON_HVX),1)
INCLUDES += -Iinc/vector -Icommon/vector
else
INCLUDES += -Iinc/scalar -Icommon/scalar
endif

ifeq ($(RUN_ON_HVX),1)
INCLUDES += -Iqhdsp_hvx/fft/test_data -Iqhdsp/fft/test_data
else
INCLUDES += -I$(HEXAGON_SDK_ROOT)/libs/qhl/scalar/src/internal
endif
INCLUDES += -I$(HEXAGON_SDK_ROOT)/incs -I$(HEXAGON_SDK_ROOT)/incs/HAP -I$(HEXAGON_SDK_ROOT)/utils/examples -I$(HEXAGON_SDK_ROOT)/rtos/qurt -I$(HEXAGON_SDK_ROOT)/rtos/qurt/compute$(Q6VERSION)/include/posix -I$(HEXAGON_SDK_ROOT)/rtos/qurt/compute$(Q6VERSION)/include/qurt -I$(HEXAGON_SDK_ROOT)/rtos/qurt/compute$(Q6VERSION)/include/
INCLUDES += -I$(HEXAGON_SDK_ROOT)/incs/stddef
ifeq ($(RUN_ON_HVX),1)
INCLUDES += -I$(HEXAGON_SDK_ROOT)/libs/qhl/scalar/inc/qhblas -I$(HEXAGON_SDK_ROOT)/libs/qhl/scalar/inc/qhmath -I$(HEXAGON_SDK_ROOT)/libs/qhl/scalar/inc/qhcomplex
INCLUDES += -I$(HEXAGON_SDK_ROOT)/libs/qhl/vector/inc/qhmath_hvx -I$(HEXAGON_SDK_ROOT)/libs/qhl/vector/inc/qhblas_hvx
endif
INCLUDES += -I$(TARGET_DIR) -I$(DEFAULT_HEXAGON_TOOLS_ROOT)/Tools/target/hexagon/lib/
# Add GoogleTest include directory
INCLUDES += -I$(HEXAGON_SDK_ROOT)/utils/googletest/gtest/include
INCLUDES += -I$(HEXAGON_SDK_ROOT)/utils/googletest/gtest/include/gtest

ifeq ($(RUN_ON_HVX),1)
CFLAGS_SIM = -mhvx -mhvx-length=128B -m$(Q6VERSION) -fPIC -fno-builtin -O2 -G0 -c -Wall -Werror -DBENCH_QHL $(INCLUDES)
CXXFLAGS_SIM = -mhvx -mhvx-length=128B -m$(Q6VERSION) -fPIC -std=c++14 -fno-builtin -O2 -G0 -c -Wall -Werror -fno-exceptions -fno-rtti -DBENCH_QHL $(INCLUDES)
CXXFLAGS_SIM += -DGTEST_HAS_PTHREAD=0
CFLAGS_DSP = -mhvx -mhvx-length=128B -m$(Q6VERSION) -fPIC -fno-builtin -O2 -G0 -c -Wall -Werror -DBENCH_QHL -DRUN_ON_ADSP $(INCLUDES)
CXXFLAGS_DSP = -mhvx -mhvx-length=128B -m$(Q6VERSION) -fPIC -std=c++14 -fno-builtin -O2 -G0 -c -Wall -Werror -fno-exceptions -fno-rtti -DBENCH_QHL -DRUN_ON_ADSP $(INCLUDES)
CXXFLAGS_DSP += -DGTEST_HAS_PTHREAD=0

LDFLAGS_SIM = -shared -mhvx -mhvx-length=128B -m$(Q6VERSION) -fPIC -G0
LDFLAGS_DSP = -shared -mhvx -mhvx-length=128B -m$(Q6VERSION) -fPIC -G0 -Wl,-Bsymbolic-functions

else
CFLAGS_SIM = -m$(Q6VERSION) -fPIC -fno-builtin -O2 -G0 -c -Wall -Werror -DBENCH_QHL $(INCLUDES)
CXXFLAGS_SIM = -m$(Q6VERSION) -fPIC -std=c++14 -fno-builtin -O2 -G0 -c -Wall -Werror -fno-exceptions -fno-rtti -DBENCH_QHL $(INCLUDES)
CXXFLAGS_SIM += -DGTEST_HAS_PTHREAD=0
CFLAGS_DSP = -m$(Q6VERSION) -fPIC -fno-builtin -O2 -G0 -c -Wall -Werror -DBENCH_QHL -DRUN_ON_ADSP $(INCLUDES)
CXXFLAGS_DSP = -m$(Q6VERSION) -fPIC -std=c++14 -fno-builtin -O2 -G0 -c -Wall -Werror -fno-exceptions -fno-rtti -DBENCH_QHL -DRUN_ON_ADSP $(INCLUDES)
CXXFLAGS_DSP += -DGTEST_HAS_PTHREAD=0

LDFLAGS_SIM = -shared -m$(Q6VERSION) -fPIC -G0
LDFLAGS_DSP = -shared -m$(Q6VERSION) -fPIC -G0 -Wl,-Bsymbolic-functions
endif


SRC_FILES = $(wildcard $(SRC_FF)/*.c)
SRC_FILES += $(wildcard $(SRC_FF)/*.cpp)

ifeq ($(RUN_ON_HVX),1)
COMMON_OBJS := $(patsubst %.c,$(OUTPUT_DIR)/sim/obj/%.o,$(wildcard common/vector/*.c))
else
COMMON_OBJS := $(patsubst %.c,$(OUTPUT_DIR)/sim/obj/%.o,$(wildcard qhdsp/common/*.c))
SCALAR_COMMON_OBJS := $(patsubst %.c,$(OUTPUT_DIR)/sim/obj/%.o,$(wildcard common/scalar/*.c))
INTERNAL_OBJS := $(patsubst %.c,$(OUTPUT_DIR)/sim/obj/%.o,$(wildcard qhdsp/internal/*.c))
endif

ifeq ($(SRC_FF),qhmath)
ifeq ($(RUN_ON_HVX),1)
	STATIC_LIBS := $(COMMON_OBJS) $(STATIC_LIBS)
endif
endif

IS_DSP = $(findstring qhdsp, $(SRC_FF))
ifeq ($(IS_DSP),qhdsp)
	STATIC_LIBS := $(COMMON_OBJS) $(SCALAR_COMMON_OBJS) $(INTERNAL_OBJS) $(STATIC_LIBS)
endif

LIBS_SIM = $(STATIC_LIBS)
LIBS_DSP = $(STATIC_LIBS)

OBJS_SIM := $(patsubst %.c,$(OUTPUT_DIR)/sim/obj/%.o,$(SRC_FILES))

ifeq ($(RUN_ON_HVX),1)
OBJS_SIM_CXX := $(patsubst %.cpp,$(OUTPUT_DIR)/sim/obj/%.o,$(SRC_FILES))
OBJS_DSP_CXX := $(patsubst %.cpp,$(OUTPUT_DIR)/dsp/obj/%.o,$(SRC_FILES))
endif

#OBJS_SIM := $(patsubst %.c,$(OUTPUT_DIR)/sim/obj/%.o,$(SRC_FILES))
#OBJS_SIM_CXX := $(patsubst %.cpp,$(OUTPUT_DIR)/sim/obj/%.o,$(SRC_FILES))
OBJS_DSP := $(patsubst %.c,$(OUTPUT_DIR)/dsp/obj/%.o,$(SRC_FILES))
OBJS_DSP_CXX := $(patsubst %.cpp,$(OUTPUT_DIR)/dsp/obj/%.o,$(SRC_FILES))
TARGETS_SIM     := $(subst /$(SRC_FF)/,/$(OUTPUT_FF)/,$(patsubst %.c,$(OUTPUT_DIR)/sim/%_qhl.so,$(SRC_FILES)))
TARGETS_SIM_CXX := $(subst /$(SRC_FF)/,/$(OUTPUT_FF)/,$(patsubst %.cpp,$(OUTPUT_DIR)/sim/%_qhl.so,$(SRC_FILES)))
TARGETS_DSP     := $(subst /$(SRC_FF)/,/$(OUTPUT_FF)/,$(patsubst %.c,$(OUTPUT_DIR)/dsp/%_qhl.so,$(SRC_FILES)))
TARGETS_DSP_CXX := $(subst /$(SRC_FF)/,/$(OUTPUT_FF)/,$(patsubst %.cpp,$(OUTPUT_DIR)/dsp/%_qhl.so,$(SRC_FILES)))
TARGETS := $(TARGETS_SIM) $(TARGETS_DSP) $(TARGETS_DSP_CXX) $(TARGETS_SIM_CXX)


ifeq ($(RUN_ON_HVX),1)
CFLAGS_SIM += -DRUN_ON_HVX=1
CXXFLAGS_SIM += -DRUN_ON_HVX=1
CFLAGS_DSP += -DRUN_ON_HVX=1
CXXFLAGS_DSP += -DRUN_ON_HVX=1
endif


$(OUTPUT_DIR)/sim/obj/$(SRC_FF)/%.o : $(SRC_FF)/%.c
	@$(CC) $(CFLAGS_SIM) -DSIM_RUN=1 $< -o $@

$(OUTPUT_DIR)/sim/obj/$(SRC_FF)/%.o : $(SRC_FF)/%.cpp
	@$(CXX) $(CXXFLAGS_SIM) -DSIM_RUN=1 $< -o $@

$(OUTPUT_DIR)/dsp/obj/$(SRC_FF)/%.o : $(SRC_FF)/%.c
	@$(CC) $(CFLAGS_DSP) $< -o $@

$(OUTPUT_DIR)/dsp/obj/$(SRC_FF)/%.o : $(SRC_FF)/%.cpp
	@$(CXX) $(CXXFLAGS_DSP) $< -o $@

ifeq ($(RUN_ON_HVX),1)
$(OUTPUT_DIR)/sim/$(OUTPUT_FF)/%_qhl.so : $(OUTPUT_DIR)/sim/obj/$(SRC_FF)/%.o
	@$(CXX) -DSIM_RUN=1 -DRUN_ON_HVX=1 $(LDFLAGS_SIM) -o $@ $< $(LIBS_SIM) $(CPLUS_LIBS)
	@echo [Simulator] Build done: $@

$(OUTPUT_DIR)/dsp/$(OUTPUT_FF)/%_qhl.so : $(OUTPUT_DIR)/dsp/obj/$(SRC_FF)/%.o
	@$(CXX) -DRUN_ON_HVX=1 $(LDFLAGS_DSP) -o $@ $< $(LIBS_DSP) $(CPLUS_LIBS)
	@echo [DSP] Build done: $@
else
$(OUTPUT_DIR)/sim/$(OUTPUT_FF)/%_qhl.so : $(OUTPUT_DIR)/sim/obj/$(SRC_FF)/%.o
	@$(CXX) -DSIM_RUN=1 $(LDFLAGS_SIM) -o $@ $< $(LIBS_SIM) $(CPLUS_LIBS)
	@echo [Simulator] Build done: $@

$(OUTPUT_DIR)/dsp/$(OUTPUT_FF)/%_qhl.so : $(OUTPUT_DIR)/dsp/obj/$(SRC_FF)/%.o
	@$(CXX) $(LDFLAGS_DSP) -o $@ $< $(LIBS_DSP) $(CPLUS_LIBS)
	@echo [DSP] Build done: $@
endif

compile : checkdirs $(TARGETS)
	@echo Target done: $(SRC_FF)
	@echo ------------------------------

# --- directories

# Workaraund for Windows : create parents directories
ADIRS = $(OUTPUT_DIR) \
		$(OUTPUT_DIR)/sim $(OUTPUT_DIR)/sim/$(OUTPUT_FF) $(OUTPUT_DIR)/sim/obj $(OUTPUT_DIR)/sim/obj/$(SRC_FF) \
		$(OUTPUT_DIR)/dsp $(OUTPUT_DIR)/dsp/$(OUTPUT_FF) $(OUTPUT_DIR)/dsp/obj $(OUTPUT_DIR)/dsp/obj/$(SRC_FF)

ifeq ($(OS),Windows_NT)
	# MKDIR = mkdir -p # work with gow
	MKDIR = mkdir
	DIRS = $(subst /,\,$(ADIRS))
else
	MKDIR = mkdir -p
	DIRS = $(ADIRS)
endif

$(DIRS):
	-@$(MKDIR) $@

checkdirs: $(DIRS)

clean :
	rm -rf $(OUTPUT_DIR)



info :
	@echo Compile tests and benchmarks for HVX on $(Q6VERSION) Hexagon architecture
qhl_hvx_libs:
	cd ${QHL_HVX_DIR} && build_cmake hexagon DSP_ARCH=${Q6VERSION}
qhl_libs:
	cd ${QHL_DIR} && build_cmake hexagon DSP_ARCH=${Q6VERSION}

gtest_libs:
	cd ${GTEST_DIR} && build_cmake hexagon DSP_ARCH=${Q6VERSION}		
# Makefile debugging trick:
# call print-VARIABLE to see the runtime value of any variable
print-% :
	@echo '$*="$($*)"'