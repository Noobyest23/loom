CXX ?= g++
CC ?= gcc

CXXFLAGS ?= -std=c++20 -Wall -Wextra -g -MMD -MP -Iinclude \
            $(shell pkg-config --cflags glfw3 2>/dev/null) \
            $(shell pkg-config --cflags glm 2>/dev/null) \
            $(shell pkg-config --cflags vulkan 2>/dev/null)

CFLAGS ?= -Wall -Wextra -g -MMD -MP -Iinclude

LDFLAGS ?= -Llib -Wl,-rpath,'.:$$ORIGIN/../lib'
LDLIBS ?= $(shell pkg-config --libs glfw3 2>/dev/null || echo -lglfw) \
          $(shell pkg-config --libs vulkan 2>/dev/null || echo -lvulkan) \
          -lsilk -ldl

BUILD_DIR := .build
BIN_DIR := .bin
TARGET := $(BIN_DIR)/$(notdir $(CURDIR))

WIN_CXX ?= zig c++ -target x86_64-windows-gnu
WIN_CC ?= zig cc -target x86_64-windows-gnu
WIN_CXXFLAGS ?= -std=c++20 -Wall -Wextra -g -MMD -MP -Iinclude -Iinclude/win64
WIN_CFLAGS ?= -Wall -Wextra -g -MMD -MP -Iinclude -Iinclude/win64
WIN_LDFLAGS ?=
WIN_LDLIBS ?= lib/win64/libglfw3.a lib/win64/libsilk.dll.a -lopengl32 -lgdi32 -luser32 -lkernel32 -lshell32

WIN_BUILD_DIR := .build/win64
WIN_TARGET := $(BIN_DIR)/$(notdir $(CURDIR)).exe
WIN_SILK_DLL := $(BIN_DIR)/silk.dll

CPP_SRCS := $(shell find src -type f -name "*.cpp" 2>/dev/null) $(wildcard *.cpp)
C_SRCS := $(shell find src -type f -name "*.c" 2>/dev/null) $(wildcard *.c)

CPP_OBJS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(CPP_SRCS))
C_OBJS := $(patsubst %.c,$(BUILD_DIR)/%.o,$(C_SRCS))
OBJS := $(CPP_OBJS) $(C_OBJS)
DEPS := $(OBJS:.o=.d)

WIN_CPP_OBJS := $(patsubst %.cpp,$(WIN_BUILD_DIR)/%.o,$(CPP_SRCS))
WIN_C_OBJS := $(patsubst %.c,$(WIN_BUILD_DIR)/%.o,$(C_SRCS))
WIN_OBJS := $(WIN_CPP_OBJS) $(WIN_C_OBJS)
WIN_DEPS := $(WIN_OBJS:.o=.d)

all: $(TARGET)

windows: $(WIN_TARGET) $(WIN_SILK_DLL)

$(TARGET): $(OBJS) | $(BIN_DIR)
	$(CXX) $(OBJS) -o $@ $(LDFLAGS) $(LDLIBS)

$(WIN_TARGET): $(WIN_OBJS) | $(BIN_DIR)
	$(WIN_CXX) $(WIN_OBJS) -o $@ $(WIN_LDFLAGS) $(WIN_LDLIBS)

$(WIN_SILK_DLL): lib/win64/silk.dll | $(BIN_DIR)
	cp $< $@

$(BUILD_DIR)/%.o: %.cpp | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -I$(dir $<) -c $< -o $@

$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -I$(dir $<) -c $< -o $@

$(WIN_BUILD_DIR)/%.o: %.cpp | $(WIN_BUILD_DIR)
	@mkdir -p $(dir $@)
	$(WIN_CXX) $(WIN_CXXFLAGS) -I$(dir $<) -c $< -o $@

$(WIN_BUILD_DIR)/%.o: %.c | $(WIN_BUILD_DIR)
	@mkdir -p $(dir $@)
	$(WIN_CC) $(WIN_CFLAGS) -I$(dir $<) -c $< -o $@

$(BUILD_DIR) $(WIN_BUILD_DIR) $(BIN_DIR):
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)

-include $(DEPS) $(WIN_DEPS)

.PHONY: all windows clean
