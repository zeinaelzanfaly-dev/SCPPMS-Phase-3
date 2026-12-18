CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -Isrc
TEST_INC := -Itests

SRC_ALL  := $(wildcard src/*.cpp src/*/*.cpp)
SRC_CORE := $(filter-out src/main.cpp,$(SRC_ALL))
TESTS    := $(wildcard tests/*.cpp)

APP_BIN  := scppms
TEST_BIN := scppms_tests

.PHONY: all test clean

all: $(APP_BIN)

$(APP_BIN): $(SRC_ALL)
	$(CXX) $(CXXFLAGS) $^ -o $@

test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): $(SRC_CORE) $(TESTS)
	$(CXX) $(CXXFLAGS) $(TEST_INC) $^ -o $@

clean:
	rm -f $(APP_BIN) $(TEST_BIN)