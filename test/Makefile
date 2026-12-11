# SPDX-License-Identifier: MIT

BUILD_DIR ?= build
GDB ?= gdb
TEST ?= clip-clamping
TEST_ARGS ?=

MATRIX_TARGETS := test-orientations test-bpp test-formats test-orientations-bpp test-orientations-formats

.PHONY: all build test gdb debug $(MATRIX_TARGETS)

all: test

build:
	cmake -S . -B "$(BUILD_DIR)" -DCMAKE_BUILD_TYPE=Debug -DPAX_TEST_ARGS:STRING="$(TEST_ARGS)" \
		-DPAX_TEST_ORIENTATIONS:BOOL="$(or $(MATRIX_ORIENTATIONS),OFF)" \
		-DPAX_TEST_FORMATS:STRING="$(MATRIX_FORMATS)"
	cmake --build "$(BUILD_DIR)" --config Debug

test: build
	cd "$(BUILD_DIR)" && ctest -C Debug --output-on-failure

test-orientations test-orientations-bpp test-orientations-formats: MATRIX_ORIENTATIONS := ON
test-bpp test-orientations-bpp: MATRIX_FORMATS := bpp
test-formats test-orientations-formats: MATRIX_FORMATS := all

$(MATRIX_TARGETS):
	$(MAKE) test BUILD_DIR="$(BUILD_DIR)/$@" \
		MATRIX_ORIENTATIONS="$(MATRIX_ORIENTATIONS)" MATRIX_FORMATS="$(MATRIX_FORMATS)"

gdb debug: build
	$(GDB) --args "$(BUILD_DIR)/$(TEST)" $(TEST_ARGS)
