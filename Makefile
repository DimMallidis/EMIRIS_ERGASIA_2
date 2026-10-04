# set compiler and flags
# flags are similar to those used in slide 35 of "Φ1-Οργάνωση&Σχεδίαση"
# opencv headers are passed as system headers so their own warnings are not shown
# -MMD -MP generate .d files so objects are rebuilt when a header changes
CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -Wpedantic -O2 -MMD -MP -Iinclude $(shell pkg-config --cflags-only-I opencv4 | sed 's/-I/-isystem /g')

# pkg-config handles openCV linking
LDFLAGS = `pkg-config --libs opencv4`

# set directories and target
SRC_DIR = src
TEST_DIR = tests
BUILD_DIR = build
TARGET = search
TEST_TARGET = $(BUILD_DIR)/run_tests

# define source and object files
SRCS = $(wildcard $(SRC_DIR)/*.cpp)
OBJS = $(patsubst $(SRC_DIR)/%.cpp, $(BUILD_DIR)/%.o, $(SRCS))

# tests use every object except main.o, which has its own main function
TEST_SRCS = $(wildcard $(TEST_DIR)/*.cpp)
TEST_OBJS = $(patsubst $(TEST_DIR)/%.cpp, $(BUILD_DIR)/tests/%.o, $(TEST_SRCS))
LIB_OBJS = $(filter-out $(BUILD_DIR)/main.o, $(OBJS))

# build rules
all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) -o $@ $^ $(LDFLAGS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/tests/%.o: $(TEST_DIR)/%.cpp
	@mkdir -p $(BUILD_DIR)/tests
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TEST_TARGET): $(LIB_OBJS) $(TEST_OBJS)
	$(CXX) -o $@ $^ $(LDFLAGS)

# build and run the unit tests
test: $(TEST_TARGET)
	./$(TEST_TARGET)

-include $(OBJS:.o=.d) $(TEST_OBJS:.o=.d)

.PHONY: all test clean
clean:
	rm -rf $(BUILD_DIR)/*.o $(BUILD_DIR)/*.d $(BUILD_DIR)/tests $(TEST_TARGET) $(TARGET)
