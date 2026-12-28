UNAME_S := $(shell uname -s)
UNAME_M := $(shell uname -m)

# ============================================================================
# OPTIONS
# ============================================================================
# OPENMP ?= no
# QUAD ?= no
# DEBUG ?= no
# STATIC ?= no

# ============================================================================
# COMPILER SETUP
# ============================================================================
ifeq ($(UNAME_S),Darwin)
	# if clang is installed, use it
	ifneq ($(shell which clang 2>/dev/null),)
		CC ?= clang
		CXX ?= clang++
	else
		GCC_BIN := $(shell brew --prefix gcc 2>/dev/null)/bin
		GCC_VERSION := $(shell ls $(GCC_BIN)/gcc-* 2>/dev/null | awk -F- '{print $$NF}' | sort -n | tail -1)
		ifneq ($(GCC_VERSION),)
			CC ?= gcc-$(GCC_VERSION)
			CXX ?= g++-$(GCC_VERSION)
		else
			CC ?= gcc
			CXX ?= g++
		endif
	endif
else ifeq ($(UNAME_S),Linux)
	CC ?= gcc
	CXX ?= g++
endif

# ============================================================================
# COMPILER FLAGS
# ============================================================================
STATIC ?= no

OPENMP ?= yes
ifeq ($(OPENMP), yes)
	ifeq ($(UNAME_S),Darwin)
		ifeq ($(findstring g++,$(CXX)),)
			LIBOMP_PREFIX := $(shell brew --prefix libomp 2>/dev/null)
			ifeq ($(strip $(LIBOMP_PREFIX)),)
				ifneq ($(wildcard /opt/homebrew/opt/libomp/include/omp.h),)
					LIBOMP_PREFIX := /opt/homebrew/opt/libomp
				else ifneq ($(wildcard /usr/local/opt/libomp/include/omp.h),)
					LIBOMP_PREFIX := /usr/local/opt/libomp
				endif
			endif
			ifneq ($(strip $(LIBOMP_PREFIX)),)
				CFLAGS += -Xpreprocessor -fopenmp -I$(LIBOMP_PREFIX)/include
				CXXFLAGS += -Xpreprocessor -fopenmp -I$(LIBOMP_PREFIX)/include -DOPENMP
				OMP_LIBS := -L$(LIBOMP_PREFIX)/lib -lomp -Wl,-rpath,$(LIBOMP_PREFIX)/lib
			else
				$(warning libomp not found via Homebrew; building without OpenMP. Install with: brew install libomp)
			endif
		else
			CFLAGS += -fopenmp
			CXXFLAGS += -fopenmp -DOPENMP
		endif
	else
		CFLAGS += -fopenmp
		CXXFLAGS += -fopenmp -DOPENMP
	endif
endif

QUAD ?= no
ifeq ($(QUAD), yes)
	CXXFLAGS += -std=gnu++17 -DQUAD
else
	CXXFLAGS += -std=c++17
endif

DEBUG ?= no
ifeq ($(DEBUG), yes)
	CFLAGS += -g -Wall -Wextra -Wpedantic -Wno-sign-compare
	CXXFLAGS += -g -Wall -Wextra -Wpedantic -Wno-sign-compare
else
	CFLAGS += -O3 -ffast-math -march=native -w
	CXXFLAGS += -O3 -ffast-math -march=native -w
endif

# ============================================================================
# CONFIG FILE
# ============================================================================
CONFIG_FILE ?= config
ifneq ("$(wildcard $(CONFIG_FILE))","")
	include $(CONFIG_FILE)
	export
endif

# ============================================================================
# DEPENDENCY PATHS
# ============================================================================
# Check Homebrew on Darwin (arm64 /opt/homebrew or x86_64 /usr/local), then system paths
ifeq ($(UNAME_S),Darwin)
	BREW_PREFIX := $(shell brew --prefix 2>/dev/null)
	ifeq ($(strip $(BREW_PREFIX)),)
		ifeq ($(UNAME_M),arm64)
			BREW_PREFIX := /opt/homebrew
		else
			BREW_PREFIX := /usr/local
		endif
	endif
	LOCAL_PREFIX := $(BREW_PREFIX)
else
	LOCAL_PREFIX := /usr/local
endif

# Only honor AMFLOW_* paths from config if the required header actually exists there
# (prevents Linux paths in tracked `config` from clobbering macOS Homebrew defaults).
# GMP
ifneq ($(wildcard $(AMFLOW_GMP_INCLUDE)/gmp.h),)
	GMP_INCLUDE := $(AMFLOW_GMP_INCLUDE)
	GMP_LIB := $(if $(wildcard $(AMFLOW_GMP_LIB)/libgmp.*),$(AMFLOW_GMP_LIB),$(LOCAL_PREFIX)/lib)
else ifeq ($(UNAME_S),Darwin)
	GMP_INCLUDE := $(LOCAL_PREFIX)/include
	GMP_LIB := $(LOCAL_PREFIX)/lib
else
	GMP_INCLUDE := /usr/include
	GMP_LIB := /usr/lib/x86_64-linux-gnu
endif

# MPFR
ifneq ($(wildcard $(AMFLOW_MPFR_INCLUDE)/mpfr.h),)
	MPFR_INCLUDE := $(AMFLOW_MPFR_INCLUDE)
	MPFR_LIB := $(if $(wildcard $(AMFLOW_MPFR_LIB)/libmpfr.*),$(AMFLOW_MPFR_LIB),$(LOCAL_PREFIX)/lib)
else ifeq ($(UNAME_S),Darwin)
	MPFR_INCLUDE := $(LOCAL_PREFIX)/include
	MPFR_LIB := $(LOCAL_PREFIX)/lib
else
	MPFR_INCLUDE := /usr/include
	MPFR_LIB := /usr/lib/x86_64-linux-gnu
endif

# MPC
ifneq ($(wildcard $(AMFLOW_MPC_INCLUDE)/mpc.h),)
	MPC_INCLUDE := $(AMFLOW_MPC_INCLUDE)
	MPC_LIB := $(if $(wildcard $(AMFLOW_MPC_LIB)/libmpc.*),$(AMFLOW_MPC_LIB),$(LOCAL_PREFIX)/lib)
else ifeq ($(UNAME_S),Darwin)
	MPC_INCLUDE := $(LOCAL_PREFIX)/include
	MPC_LIB := $(LOCAL_PREFIX)/lib
else
	MPC_INCLUDE := /usr/include
	MPC_LIB := /usr/lib/x86_64-linux-gnu
endif

# yaml-cpp
ifneq ($(wildcard $(AMFLOW_YAML_CPP_INCLUDE)/yaml-cpp/yaml.h),)
	YAML_INCLUDE := $(AMFLOW_YAML_CPP_INCLUDE)
	YAML_LIB := $(if $(wildcard $(AMFLOW_YAML_CPP_LIB)/libyaml-cpp.*),$(AMFLOW_YAML_CPP_LIB),$(LOCAL_PREFIX)/lib)
else ifeq ($(UNAME_S),Darwin)
	YAML_INCLUDE := $(LOCAL_PREFIX)/include
	YAML_LIB := $(LOCAL_PREFIX)/lib
else
	YAML_INCLUDE := /usr/include
	YAML_LIB := /usr/lib/x86_64-linux-gnu
endif

# Boost
ifneq ($(wildcard $(AMFLOW_BOOST_INCLUDE)/boost/multiprecision/mpc.hpp),)
	BOOST_INCLUDE := $(AMFLOW_BOOST_INCLUDE)
else ifeq ($(UNAME_S),Darwin)
	BOOST_INCLUDE := $(LOCAL_PREFIX)/include
else
	BOOST_INCLUDE := /usr/local/include
endif

# MPSolve
# avoid hard-coding mpsolve path in release builds; verify config path exists
ifeq ($(STATIC), yes)
	MPSOLVE =
else
	ifeq ($(wildcard $(MPSOLVE)),)
		MPSOLVE := $(shell command -v mpsolve 2>/dev/null)
	endif
	ifeq ($(strip $(MPSOLVE)),)
		MPSOLVE := $(firstword $(wildcard $(HOME)/.local/bin/mpsolve $(HOME)/.feynall/bin/mpsolve $(LOCAL_PREFIX)/bin/mpsolve))
	endif
endif

# ============================================================================
# INCLUDE/LIB FLAGS
# ============================================================================
# Deduplicate include paths (some may resolve to same directory)
_INC_PATHS := $(sort $(GMP_INCLUDE) $(MPFR_INCLUDE) $(MPC_INCLUDE) $(YAML_INCLUDE) $(BOOST_INCLUDE))
CFLAGS += $(addprefix -I, $(_INC_PATHS))
CXXFLAGS += $(addprefix -I, $(_INC_PATHS))

ifneq ($(MPSOLVE),)
	CXXFLAGS += -DMPSOLVE=\"$(MPSOLVE)\"
endif

# ============================================================================
# LIBRARY FLAGS
# ============================================================================
LIBDIRS := $(addprefix -L, $(sort $(filter-out /usr/lib% /usr/local/lib, $(MPC_LIB) $(MPFR_LIB) $(GMP_LIB) $(YAML_LIB))))

USE_MIMALLOC ?= auto
ifeq ($(USE_MIMALLOC), auto)
	_HAS_MIMALLOC := $(shell printf 'int main(){return 0;}\n' | $(CXX) -x c++ - $(LIBDIRS) -lmimalloc -o /dev/null 2>/dev/null && echo yes || echo no)
else
	_HAS_MIMALLOC := $(USE_MIMALLOC)
endif

ifeq ($(_HAS_MIMALLOC), yes)
	LIBS := -lmimalloc -lmpc -lmpfr -lgmp -lyaml-cpp -lm $(OMP_LIBS)
else
	LIBS := -lmpc -lmpfr -lgmp -lyaml-cpp -lm $(OMP_LIBS)
endif

ifeq ($(QUAD), yes)
	LIBS += -lquadmath
endif

ifeq ($(UNAME_S),Darwin)
	MPC_STATIC_LIB := $(firstword $(wildcard $(MPC_LIB)/libmpc.a))
	MPFR_STATIC_LIB := $(firstword $(wildcard $(MPFR_LIB)/libmpfr.a))
	GMP_STATIC_LIB := $(firstword $(wildcard $(GMP_LIB)/libgmp.a))
	YAML_STATIC_LIB := $(firstword $(wildcard $(YAML_LIB)/libyaml-cpp.a))
	MAC_STATIC_LIBS := $(MPC_STATIC_LIB) $(MPFR_STATIC_LIB) $(GMP_STATIC_LIB) $(YAML_STATIC_LIB)
	MAC_STATIC_LIBS := $(strip $(MAC_STATIC_LIBS))
endif

# ============================================================================
# OUTPUT FILES
# ============================================================================
DESOLVER_OUT := desolver
LINK_OUT := link

# ============================================================================
# DIRECTORIES
# ============================================================================
INCLUDE_DIR := include
SRC_DIR := src
OBJ_DIR := obj

$(shell mkdir -p $(OBJ_DIR))

# ============================================================================
# SOURCE FILES
# ============================================================================
C_SOURCES := $(wildcard $(SRC_DIR)/*.c)
CPP_SOURCES := $(wildcard $(SRC_DIR)/*.cpp)
C_OBJECTS := $(C_SOURCES:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
CPP_OBJECTS := $(CPP_SOURCES:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)
HEADERS := $(wildcard $(INCLUDE_DIR)/*.hpp)

# ============================================================================
# WSTP/MATHEMATICA SETUP
# ============================================================================
VERSION ?= 13.1

# Only require WSTP when building targets that actually need the Mathematica link.
# For example, `make desolver` in CI should not fail just because WSTP is absent.
ifeq ($(strip $(MAKECMDGOALS)),)
	NEED_WSTP := yes
else ifneq ($(filter all rebuild link,$(MAKECMDGOALS)),)
	NEED_WSTP := yes
else
	NEED_WSTP := no
endif

ifeq ($(NEED_WSTP),yes)
	ifeq ($(UNAME_S),Darwin)
		ifeq ($(UNAME_M),arm64)
			SYS ?= MacOSX-ARM64
		else
			SYS ?= MacOSX-x86-64
		endif
		WSTP_CANDIDATES := \
			$(wildcard /Applications/Mathematica*.app/Contents/SystemFiles/Links/WSTP/DeveloperKit/$(SYS)) \
			$(wildcard /Applications/Wolfram*.app/Contents/SystemFiles/Links/WSTP/DeveloperKit/$(SYS))
		INSTALLDIR ?= $(patsubst %/SystemFiles/Links/WSTP/DeveloperKit/$(SYS),%,$(firstword $(WSTP_CANDIDATES)))
		ifeq ($(strip $(INSTALLDIR)),)
			INSTALLDIR := /Applications/Mathematica.app/Contents
		endif
	else
		ifeq ($(UNAME_M),aarch64)
			SYS ?= Linux-ARM64
		else
			SYS ?= Linux-x86-64
		endif
		WSTP_CANDIDATES := $(wildcard /usr/local/Wolfram/Mathematica/*/SystemFiles/Links/WSTP/DeveloperKit/$(SYS))
		INSTALLDIR ?= $(patsubst %/SystemFiles/Links/WSTP/DeveloperKit/$(SYS),%,$(firstword $(WSTP_CANDIDATES)))
		ifeq ($(strip $(INSTALLDIR)),)
			INSTALLDIR := /usr/local/Wolfram/Mathematica/$(VERSION)
		endif
	endif

	WSLINKDIR := $(if $(WSLINKDIR),$(WSLINKDIR),$(INSTALLDIR)/SystemFiles/Links/WSTP/DeveloperKit/$(SYS))
	CADDSDIR := $(WSLINKDIR)/CompilerAdditions

	ifneq ($(wildcard $(CADDSDIR)/libWSTP64i4.*),)
		WSTP_LIB := WSTP64i4
	else ifneq ($(wildcard $(CADDSDIR)/libWSTPi4.*),)
		WSTP_LIB := WSTPi4
	else
		WSTP_LIB := WSTP64i4
	endif

	# Check WSTP only for targets that actually depend on it.
	ifeq ($(wildcard $(CADDSDIR)/lib$(WSTP_LIB).*),)
$(error "WSTP library not found in $(CADDSDIR). Please set correct path in config file or install Mathematica with C/C++ support.")
	endif
endif

# ============================================================================
# RULES
# ============================================================================
.PHONY: all clean pre rebuild

all: pre $(DESOLVER_OUT) $(LINK_OUT)

pre:
	@mkdir -p $(OBJ_DIR)

# desolver: static binary (excludes linktm.o and link.o)
$(DESOLVER_OUT): $(C_OBJECTS) $(filter-out $(OBJ_DIR)/linktm.o $(OBJ_DIR)/link.o,$(CPP_OBJECTS))
	$(CXX) $(CXXFLAGS) -o $@ $^ $(DESOLVER_LDFLAGS)

# link binary
$(LINK_OUT): $(OBJ_DIR)/linktm.o $(OBJ_DIR)/link.o $(filter-out $(OBJ_DIR)/$(DESOLVER_OUT).o,$(CPP_OBJECTS))
	$(CXX) $(CXXFLAGS) -I$(INCLUDE_DIR) -I$(CADDSDIR) -o $@ $^ $(LINK_LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(HEADERS)
	$(CC) $(CFLAGS) -I$(INCLUDE_DIR) -c $< -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -I$(INCLUDE_DIR) -c $< -o $@

# WSTP template handling
$(SRC_DIR)/linktm.cxx: $(SRC_DIR)/link.tm $(SRC_DIR)/link.cxx $(CPP_OBJECTS)
	$(CADDSDIR)/wsprep $< -o $@

$(OBJ_DIR)/linktm.o: $(SRC_DIR)/linktm.cxx
	$(CXX) $(CXXFLAGS) -I$(CADDSDIR) -I$(INCLUDE_DIR) -c $< -o $@

$(OBJ_DIR)/link.o: $(SRC_DIR)/link.cxx $(HEADERS)
	$(CXX) $(CXXFLAGS) -I$(CADDSDIR) -I$(INCLUDE_DIR) -c $< -o $@

# ============================================================================
# LINKING FLAGS
# ============================================================================
ifeq ($(UNAME_S),Linux)
  # desolver: fully static when STATIC=yes, dynamic when no
  # link: fully static except libc and libm when STATIC=yes, dynamic when no
  LINK_LIBS := -l$(WSTP_LIB) -lpthread -lrt -luuid -ldl
  ifeq ($(STATIC),yes)
    DESOLVER_LDFLAGS := -static -static-libgcc -static-libstdc++ $(LIBDIRS) $(LIBS)
    LINK_LDFLAGS := -static-libgcc -static-libstdc++ $(LIBDIRS) -L$(CADDSDIR) -Wl,-Bstatic $(LIBS) $(LINK_LIBS)
  else
    DESOLVER_LDFLAGS := $(LIBDIRS) $(LIBS)
    LINK_LDFLAGS := $(LIBDIRS) -L$(CADDSDIR) $(LIBS) $(LINK_LIBS)
    LINK_LDFLAGS += -Wl,-rpath,$(CADDSDIR)
  endif
else ifeq ($(UNAME_S),Darwin)
  # desolver: fully static except libSystem and libc++ when STATIC=yes, dynamic when no
  # link: fully static except libSystem and libc++ when STATIC=yes, dynamic when no
  ifeq ($(STATIC),yes)
    ifneq ($(MAC_STATIC_LIBS),)
      DESOLVER_LDFLAGS := $(MAC_STATIC_LIBS)
      DESOLVER_LDFLAGS += -lm
	  LINK_LDFLAGS := $(MAC_STATIC_LIBS)
      LINK_LDFLAGS += -L$(CADDSDIR) -l$(WSTP_LIB) -lpthread -framework CoreFoundation -lm
    else
      DESOLVER_LDFLAGS := $(LIBDIRS) $(LIBS)
	  LINK_LDFLAGS := $(LIBDIRS) -L$(CADDSDIR) $(LIBS) -l$(WSTP_LIB) -lpthread -framework CoreFoundation
    endif
  else
    DESOLVER_LDFLAGS := $(LIBDIRS) $(LIBS)
    LINK_LDFLAGS := $(LIBDIRS) -L$(CADDSDIR) $(LIBS) -l$(WSTP_LIB) -lpthread -framework CoreFoundation
  endif
  LINK_LDFLAGS += -Wl,-rpath,$(CADDSDIR)
endif

# ============================================================================
# CLEAN
# ============================================================================
clean:
	rm -rf $(OBJ_DIR) $(DESOLVER_OUT) $(LINK_OUT)
	rm -f $(SRC_DIR)/linktm.cxx

rebuild: clean all
