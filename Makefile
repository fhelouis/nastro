# FCP NASTRO
#   make          build/nastro (riga di comando)
#   make test     prove del motore
#   make clean

UNAME := $(shell uname)
ifeq ($(UNAME),Darwin)
ARCHS ?= -arch arm64 -arch x86_64
MINOS ?= -mmacosx-version-min=11.0
endif

CXX      ?= clang++
CXXFLAGS := $(ARCHS) $(MINOS) -O2 -Wall -Wextra -std=c++17 -Iengine/include
BUILD    := build

ENGINE_SRC := $(wildcard engine/src/*.cpp)
ENGINE_HDR := $(wildcard engine/include/nastro/*.h)

.PHONY: all test clean presets

all: presets $(BUILD)/nastro

# preset di fabbrica: presets.json -> engine/include/nastro/Presets.h e ui/presets-data.js
presets: engine/include/nastro/Presets.h ui/presets-data.js
engine/include/nastro/Presets.h ui/presets-data.js: presets.json tools/gen-presets.py engine/src/Nastro.cpp
	python3 -I tools/gen-presets.py

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/nastro: tools/nastro.cpp $(ENGINE_SRC) $(ENGINE_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) -o $@ tools/nastro.cpp $(ENGINE_SRC)

$(BUILD)/nastro_test: tests/nastro_test.cpp $(ENGINE_SRC) $(ENGINE_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) -o $@ tests/nastro_test.cpp $(ENGINE_SRC)

test: presets $(BUILD)/nastro_test
	./$(BUILD)/nastro_test

clean:
	rm -rf $(BUILD)

include plugin/plugin.mk
