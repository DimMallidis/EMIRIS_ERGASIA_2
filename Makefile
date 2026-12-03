# set compiler and flags
# flags are similar to those used in slide 35 of "Φ1-Οργάνωση&Σχεδίαση"
# opencv and eigen headers are passed as system headers so their own warnings are not shown
# -MMD -MP generate .d files so objects are rebuilt when a header changes
CXX = g++
# eigen is header only, if pkg-config does not know it we use the default folder of the libeigen3-dev package
OPENCV_INC := $(shell pkg-config --cflags-only-I opencv4)
EIGEN_INC := $(shell pkg-config --cflags-only-I eigen3 2>/dev/null)
ifeq ($(strip $(EIGEN_INC)),)
EIGEN_INC = -I/usr/include/eigen3
endif
CXXFLAGS = -std=c++20 -Wall -Wextra -Wpedantic -O2 -MMD -MP -Iinclude $(subst -I,-isystem ,$(OPENCV_INC) $(EIGEN_INC))

# pkg-config handles openCV linking, eigen is header only so it needs no linking
LDFLAGS = `pkg-config --libs opencv4`

# set directories
SRC_DIR = src
BUILD_DIR = build

# each program has its own file with main, everything else is shared by both
# search is the program of assignment 1, verify is the program of assignment 2
SEARCH_MAIN = $(SRC_DIR)/main.cpp
VERIFY_MAIN = $(SRC_DIR)/verify_main.cpp

# define source and object files
SRCS = $(wildcard $(SRC_DIR)/*.cpp)
COMMON_SRCS = $(filter-out $(SEARCH_MAIN) $(VERIFY_MAIN), $(SRCS))
COMMON_OBJS = $(patsubst $(SRC_DIR)/%.cpp, $(BUILD_DIR)/%.o, $(COMMON_SRCS))
SEARCH_OBJ = $(BUILD_DIR)/main.o
VERIFY_OBJ = $(BUILD_DIR)/verify_main.o

# build rules, "make" builds both programs, "make search" or "make verify" builds one
all: search verify

search: $(COMMON_OBJS) $(SEARCH_OBJ)
	$(CXX) -o $@ $^ $(LDFLAGS)

verify: $(COMMON_OBJS) $(VERIFY_OBJ)
	$(CXX) -o $@ $^ $(LDFLAGS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

-include $(COMMON_OBJS:.o=.d) $(SEARCH_OBJ:.o=.d) $(VERIFY_OBJ:.o=.d)

.PHONY: all clean
clean:
	rm -rf $(BUILD_DIR)/*.o $(BUILD_DIR)/*.d search verify
