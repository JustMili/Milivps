CC       := gcc
CXX      := g++
DEPFLAGS := -MMD -MP
CFLAGS   := -O2 -Wall -Wextra -Ithird_party -DMG_TLS=MG_TLS_BUILTIN $(DEPFLAGS)
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -pthread -Isrc -Ithird_party -DMG_TLS=MG_TLS_BUILTIN $(DEPFLAGS)
LDFLAGS  := -pthread

BUILD_DIR := build
TARGET    := $(BUILD_DIR)/milivps
C_SRC     := third_party/mongoose.c
C_OBJ     := $(BUILD_DIR)/mongoose.o

CXX_SRCS  := src/main.cpp src/utils.cpp src/auth.cpp src/routes/routes.cpp src/routes/manage_db.cpp src/databases/db_primary.cpp src/databases/names.cpp src/art/art.cpp src/databases/wake.cpp src/routes/r_wake.cpp src/routes/r_name_db.cpp src/databases/ram_states.cpp src/routes/r_states.cpp
CXX_OBJS  := $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(CXX_SRCS))
DEPS      := $(C_OBJ:.o=.d) $(CXX_OBJS:.o=.d)

all: $(TARGET)

$(C_OBJ): $(C_SRC) Makefile
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: src/%.cpp Makefile
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TARGET): $(C_OBJ) $(CXX_OBJS)
	$(CXX) $(C_OBJ) $(CXX_OBJS) -o $@ $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR)

-include $(DEPS)

.PHONY: all run clean