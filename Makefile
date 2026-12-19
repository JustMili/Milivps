CC       := gcc
CXX      := g++
CFLAGS   := -O2 -Wall -Wextra -Ithird_party -DMG_TLS=MG_TLS_BUILTIN
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -pthread -Ithird_party -DMG_TLS=MG_TLS_BUILTIN
LDFLAGS  := -pthread

BUILD_DIR := build
TARGET    := $(BUILD_DIR)/server
C_SRC     := third_party/mongoose.c
C_OBJ     := $(BUILD_DIR)/mongoose.o
CXX_SRC   := src/main.cpp
CXX_OBJ   := $(BUILD_DIR)/main.o

all: $(TARGET)

$(C_OBJ): $(C_SRC) third_party/mongoose.h
	mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $(C_SRC) -o $(C_OBJ)

$(CXX_OBJ): $(CXX_SRC) third_party/mongoose.h
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $(CXX_SRC) -o $(CXX_OBJ)

$(TARGET): $(C_OBJ) $(CXX_OBJ)
	$(CXX) $(C_OBJ) $(CXX_OBJ) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all run clean