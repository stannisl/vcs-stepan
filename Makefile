CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Iinclude -Isrc
TARGET := vcs
SRC := $(wildcard src/*.cpp)
BUILD := bin
BINARY := $(BUILD)/$(TARGET)

all: $(BINARY)

$(BINARY): $(BUILD) $(SRC)
	$(CXX) $(CXXFLAGS) -o $@ $(SRC)

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -f $(BINARY)

.PHONY: all clean
