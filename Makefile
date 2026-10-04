# set compiler and flags
# flags are similar to those used in slide 35 of "Φ1-Οργάνωση&Σχεδίαση"
CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -Wpedantic -O2 -Iinclude `pkg-config --cflags opencv4`

# pkg-config handles openCV linking
LDFLAGS = `pkg-config --libs opencv4`

# set directories and target
SRC_DIR = src
BUILD_DIR = build
TARGET = search

# define source and object files
SRCS = $(wildcard $(SRC_DIR)/*.cpp)
OBJS = $(patsubst $(SRC_DIR)/%.cpp, $(BUILD_DIR)/%.o, $(SRCS))

# build rules
all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) -o $@ $^ $(LDFLAGS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

.PHONY: clean
clean:
	rm -rf $(BUILD_DIR)/*.o $(TARGET)