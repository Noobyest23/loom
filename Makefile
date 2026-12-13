CXX ?= g++
CC ?= gcc

CXXFLAGS ?= -std=c++20 -Wall -Wextra -g -MMD -MP -Iinclude \
            $(shell pkg-config --cflags glfw3 2>/dev/null) \
            $(shell pkg-config --cflags glm 2>/dev/null) \
            $(shell pkg-config --cflags vulkan 2>/dev/null)

CFLAGS ?= -Wall -Wextra -g -MMD -MP -Iinclude

LDFLAGS ?= -Llib -Wl,-rpath,'$$ORIGIN/../lib'
LDLIBS ?= $(shell pkg-config --libs glfw3 2>/dev/null || echo -lglfw) \
          $(shell pkg-config --libs vulkan 2>/dev/null || echo -lvulkan) \
          -lsilk -ldl

BUILD_DIR := .build
BIN_DIR := .bin
TARGET := $(BIN_DIR)/$(notdir $(CURDIR))

CPP_SRCS := $(shell find src -type f -name "*.cpp" 2>/dev/null) $(wildcard *.cpp)
C_SRCS := $(shell find src -type f -name "*.c" 2>/dev/null) $(wildcard *.c)

CPP_OBJS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(CPP_SRCS))
C_OBJS := $(patsubst %.c,$(BUILD_DIR)/%.o,$(C_SRCS))
OBJS := $(CPP_OBJS) $(C_OBJS)
DEPS := $(OBJS:.o=.d)

all: $(TARGET)

$(TARGET): $(OBJS) | $(BIN_DIR)
	$(CXX) $(OBJS) -o $@ $(LDFLAGS) $(LDLIBS)

$(BUILD_DIR)/%.o: %.cpp | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -I$(dir $<) -c $< -o $@

$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -I$(dir $<) -c $< -o $@

$(BUILD_DIR) $(BIN_DIR):
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)

-include $(DEPS)

.PHONY: all clean
