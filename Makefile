CC       := gcc
CXX      := g++
CFLAGS   := -O2 -Wall -Wextra -Ithird_party -DMG_TLS=MG_TLS_BUILTIN
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -pthread -Isrc -Ithird_party -DMG_TLS=MG_TLS_BUILTIN
LDFLAGS  := -pthread

BUILD_DIR := build
TARGET    := $(BUILD_DIR)/server
C_SRC     := third_party/mongoose.c
C_OBJ     := $(BUILD_DIR)/mongoose.o

CXX_SRCS  := src/main.cpp src/utils.cpp
CXX_OBJS  := $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(CXX_SRCS))

all: $(TARGET)

$(C_OBJ): $(C_SRC) third_party/mongoose.h
	mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $(C_SRC) -o $(C_OBJ)

$(BUILD_DIR)/%.o: src/%.cpp third_party/mongoose.h
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TARGET): $(C_OBJ) $(CXX_OBJS)
	$(CXX) $(C_OBJ) $(CXX_OBJS) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all run clean