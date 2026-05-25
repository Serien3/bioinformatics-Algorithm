CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude
BUILD_DIR := build
CORE_SRC := src/bwt.cpp src/fasta.cpp src/fm_index.cpp src/index_io.cpp src/indexed_text.cpp src/suffix_array.cpp
CORE_OBJ := $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(CORE_SRC))

.PHONY: all test clean

all: $(BUILD_DIR)/bwt_index $(BUILD_DIR)/bwt_tests

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: src/%.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/bwt_index: $(CORE_OBJ) src/main.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(CORE_OBJ) src/main.cpp -o $@

$(BUILD_DIR)/bwt_tests: $(CORE_OBJ) tests/test_main.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(CORE_OBJ) tests/test_main.cpp -o $@

test: $(BUILD_DIR)/bwt_tests
	$(BUILD_DIR)/bwt_tests

clean:
	rm -rf $(BUILD_DIR)
