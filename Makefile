CC := gcc
CFLAGS_COMMON := -Wall -Wextra -Wpedantic -Werror
CFLAGS_DEBUG := -O0 -g3
CFLAGS_RELEASE := -O3 -DNDEBUG -flto -march=native
CFLAGS_VARIANT_DEBUG := -DBUILD_VARIANT=\"debug\"
CFLAGS_VARIANT_RELEASE := -DBUILD_VARIANT=\"release\"
LIBS := $(shell pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf) -lSDL2_mixer -lm
SOURCES := src/*.c
DEBUG_DIR := bin/debug
RELEASE_DIR := bin/release
DEBUG_TARGET := $(DEBUG_DIR)/engine-debug
RELEASE_TARGET := $(RELEASE_DIR)/engine-release
APT_DEPS := libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev libsdl2-mixer-dev

.PHONY: all deps build release run run-release bench-summary clean help

all: build release

deps:
	@if ! command -v apt-get >/dev/null 2>&1; then \
		echo "make deps currently supports Debian/Ubuntu (apt-get)."; \
		echo "Install manually: $(APT_DEPS)"; \
		exit 1; \
	fi
	sudo apt-get update
	sudo apt-get install -y $(APT_DEPS)

build:
	mkdir -p $(DEBUG_DIR)
	$(CC) $(CFLAGS_COMMON) $(CFLAGS_DEBUG) $(CFLAGS_VARIANT_DEBUG) $(SOURCES) -o $(DEBUG_TARGET) $(LIBS)

release:
	mkdir -p $(RELEASE_DIR)
	$(CC) $(CFLAGS_COMMON) $(CFLAGS_RELEASE) $(CFLAGS_VARIANT_RELEASE) $(SOURCES) -o $(RELEASE_TARGET) $(LIBS)

run: build
	./$(DEBUG_TARGET)

run-release: release
	./$(RELEASE_TARGET)

bench-summary:
	./scripts/benchmark_summary.sh

clean:
	rm -f $(DEBUG_TARGET) $(RELEASE_TARGET)

help:
	@echo "Available targets:"
	@echo "  make deps         - Install SDL build dependencies (Debian/Ubuntu)"
	@echo "  make all          - Build both debug and release binaries"
	@echo "  make build        - Compile debug build to $(DEBUG_TARGET) (-O0 -g3)"
	@echo "  make release      - Compile optimized release build to $(RELEASE_TARGET) (-O3 -DNDEBUG -flto -march=native)"
	@echo "  make run          - Build debug and run $(DEBUG_TARGET)"
	@echo "  make run-release  - Build release and run $(RELEASE_TARGET)"
	@echo "  make bench-summary - Summarize benchmark run CSV files"
	@echo "  make clean  - Remove build artifacts"
	@echo "  make help   - Show this message"
