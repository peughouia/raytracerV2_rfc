# Convenience Makefile wrapping CMake workflows
# (Useful in devcontainers, Linux, macOS, and MSYS2)

BUILD_DIR ?= build
BUILD_TYPE ?= Debug
# make run renders with an optimised build, in its own folder (the "release" preset's)
RELEASE_DIR ?= build-release
# The scene to render and the PNG to write (RFC part 01 scene file)
ARGS ?= scenes/set-1/set.json image.png

.PHONY: all configure build run test clean help

all: build

help:
	@echo "Available targets:"
	@echo "  make configure   - Run CMake configuration in $(BUILD_DIR)/"
	@echo "  make build       - Compile the library, executable, and test suite"
	@echo "  make run         - Render a scene with a Release build in $(RELEASE_DIR)/ (ARGS=\"scene.json out.png\")"
	@echo "  make test        - Run unit tests via CTest"
	@echo "  make clean       - Remove build directories"

configure:
	@if command -v ninja >/dev/null 2>&1; then \
		cmake -B $(BUILD_DIR) -S . -G Ninja -DCMAKE_BUILD_TYPE=$(BUILD_TYPE); \
	else \
		cmake -B $(BUILD_DIR) -S . -DCMAKE_BUILD_TYPE=$(BUILD_TYPE); \
	fi

build: configure
	cmake --build $(BUILD_DIR)

run:
	$(MAKE) build BUILD_DIR=$(RELEASE_DIR) BUILD_TYPE=Release
	$(RELEASE_DIR)/bin/raytracer $(ARGS)

test: build
	@if [ -f $(BUILD_DIR)/CTestTestfile.cmake ]; then \
		ctest --test-dir $(BUILD_DIR) --output-on-failure; \
	elif [ -d $(BUILD_DIR)/unix-debug ] && [ -f $(BUILD_DIR)/unix-debug/CTestTestfile.cmake ]; then \
		ctest --test-dir $(BUILD_DIR)/unix-debug --output-on-failure; \
	else \
		ctest --test-dir $(BUILD_DIR) --output-on-failure; \
	fi

clean:
	rm -rf $(BUILD_DIR) $(RELEASE_DIR)
