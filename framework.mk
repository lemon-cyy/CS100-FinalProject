# CS100 HW7: Angry Birds. Linux / macOS; both C dependencies are vendored.
PROJECT := AngryBirds
BUILD_DIR := build
PROGRAM := $(BUILD_DIR)/$(PROJECT)
RAYLIB := third_party/raylib/src
BOX2D := third_party/box2d

CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -O2 -g
CFLAGS := -std=c17 -O2 -w
CPPFLAGS := -MMD -MP
PROJECT_CPPFLAGS := -Iinclude -isystem $(RAYLIB) -isystem $(BOX2D)/include
RAYLIB_CPPFLAGS := -DPLATFORM_DESKTOP_GLFW -DGRAPHICS_API_OPENGL_33 \
                  -I$(RAYLIB) -I$(RAYLIB)/external/glfw/include
BOX2D_CPPFLAGS := -I$(BOX2D)/include -DBOX2D_DISABLE_SIMD
PHYSICS_FP_FLAGS := -fno-fast-math -ffp-contract=off
ifeq ($(shell uname -s),Darwin)
ifeq ($(origin CC),default)
CC := clang
endif
ifeq ($(origin CXX),default)
CXX := clang++
endif
GLFW_FLAGS := -x objective-c
LDLIBS := -framework OpenGL -framework Cocoa -framework IOKit -framework CoreAudio -framework CoreVideo
else
RAYLIB_CPPFLAGS += -D_GNU_SOURCE
BOX2D_CPPFLAGS += -D_POSIX_C_SOURCE=200809L
GLFW_FLAGS := -D_GLFW_X11
LDLIBS := -lGL -lm -lpthread -ldl -lrt
endif

FRAMEWORK_SRCS := $(wildcard src/Framework/*.cpp)
FRAMEWORK_OBJS := $(BUILD_DIR)/obj/main.o $(patsubst src/%.cpp,$(BUILD_DIR)/obj/%.o,$(FRAMEWORK_SRCS))
RAYLIB_MODULES := rcore rshapes rtextures rtext rmodels raudio utils rglfw
RAYLIB_OBJS := $(addprefix $(BUILD_DIR)/raylib/,$(addsuffix .o,$(RAYLIB_MODULES)))
BOX2D_OBJS := $(patsubst $(BOX2D)/src/%.c,$(BUILD_DIR)/box2d/%.o,$(wildcard $(BOX2D)/src/*.c))
THIRD_PARTY_LIBS := $(BUILD_DIR)/raylib.a $(BUILD_DIR)/box2d.a

.PHONY: all run clean
all: $(PROGRAM)
run: $(PROGRAM)
	./$(PROGRAM) $(RUN_ARGS)
clean:
	rm -rf -- $(BUILD_DIR)

$(BUILD_DIR)/obj/main.o: src/main.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(PROJECT_CPPFLAGS) $(CXXFLAGS) $(PHYSICS_FP_FLAGS) -c $< -o $@

$(BUILD_DIR)/obj/Framework/%.o: src/Framework/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(PROJECT_CPPFLAGS) $(CXXFLAGS) $(PHYSICS_FP_FLAGS) -c $< -o $@

$(BUILD_DIR)/raylib.a: $(RAYLIB_OBJS)
	$(AR) rcs $@ $^
$(BUILD_DIR)/box2d.a: $(BOX2D_OBJS)
	$(AR) rcs $@ $^

$(BUILD_DIR)/raylib/rglfw.o: $(RAYLIB)/rglfw.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(RAYLIB_CPPFLAGS) $(GLFW_FLAGS) $(CFLAGS) -c $< -o $@
$(BUILD_DIR)/raylib/%.o: $(RAYLIB)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(RAYLIB_CPPFLAGS) $(CFLAGS) -c $< -o $@
$(BUILD_DIR)/box2d/%.o: $(BOX2D)/src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(BOX2D_CPPFLAGS) $(CFLAGS) $(PHYSICS_FP_FLAGS) -c $< -o $@

-include $(FRAMEWORK_OBJS:.o=.d) $(RAYLIB_OBJS:.o=.d) $(BOX2D_OBJS:.o=.d)
