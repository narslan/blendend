PRIV_DIR := $(MIX_APP_PATH)/priv
NIF_PATH := $(PRIV_DIR)/blendend.so
C_SRC := $(shell pwd)/c_src
SOURCES := $(wildcard $(C_SRC)/*.cpp $(C_SRC)/*/*.cpp)

BLEND2D_REPO := https://github.com/blend2d/blend2d.git
BLEND2D_REV  := 67a7d22e6f13acb5b84de6356d34fde0299ae6d4
ASMJIT_REPO  := https://github.com/asmjit/asmjit.git
ASMJIT_REV   := 278dfe979a2facad7de271ff152af5868dd4d395

# Allow local override during dev (e.g. BLEND2D_DIR=../blend2d mix compile)
BUILD_DEPS_DIR := $(MIX_APP_PATH)/_blend2d_build
BLEND2D_DIR ?= $(BUILD_DEPS_DIR)/blend2d
BLEND2D_BUILD := $(BUILD_DEPS_DIR)/build
BLEND2D_LIB := $(BLEND2D_BUILD)/libblend2d.a

CXX ?= g++
CPPFLAGS := -shared -fPIC -fvisibility=hidden -std=c++20 -Wall -Wextra -DBL_STATIC
CPPFLAGS += -I$(ERTS_INCLUDE_DIR) -I$(BLEND2D_DIR)
LDFLAGS := $(BLEND2D_LIB) -lpthread 

ifdef DEBUG
  CPPFLAGS += -g
  CMAKE_BUILD_TYPE := Debug
else
  CPPFLAGS += -O3
  CMAKE_BUILD_TYPE := Release
endif

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
	JOBS ?= $(shell sysctl -n hw.ncpu)
  CPPFLAGS += -undefined dynamic_lookup -flat_namespace
else
	JOBS ?= $(shell nproc)
  LDFLAGS += -ldl -lm -lrt
endif


all: $(NIF_PATH)
	@ echo > /dev/null

# 1. Fetch blend2d + asmjit if BLEND2D_DIR doesn't exist
$(BLEND2D_DIR)/CMakeLists.txt:
	@ mkdir -p $(BUILD_DEPS_DIR)
	git clone --depth 1 $(BLEND2D_REPO) $(BLEND2D_DIR)
	cd $(BLEND2D_DIR) && git fetch --depth 1 origin $(BLEND2D_REV) && git checkout FETCH_HEAD
	git clone --depth 1 $(ASMJIT_REPO) $(BLEND2D_DIR)/3rdparty/asmjit
	cd $(BLEND2D_DIR)/3rdparty/asmjit && git fetch --depth 1 origin $(ASMJIT_REV) && git checkout FETCH_HEAD

# 2. Build static libblend2d.a
$(BLEND2D_LIB): $(BLEND2D_DIR)/CMakeLists.txt
	cmake -S $(BLEND2D_DIR) -B $(BLEND2D_BUILD) \
		-DCMAKE_BUILD_TYPE=$(CMAKE_BUILD_TYPE) \
		-DCMAKE_POSITION_INDEPENDENT_CODE=ON \
		-DBLEND2D_STATIC=ON
	cmake --build $(BLEND2D_BUILD) --config $(CMAKE_BUILD_TYPE) -j$(JOBS)

# 3. Compile NIF and statically link libblend2d.a
$(NIF_PATH): $(BLEND2D_LIB) $(SOURCES)
	@ mkdir -p $(PRIV_DIR)
	$(CXX) $(CPPFLAGS) $(SOURCES) -o $(NIF_PATH) $(LDFLAGS)
