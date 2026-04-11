CC := gcc
CFLAGS := -Wall -Wextra -Wpedantic -Werror
LIBS := $(shell pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf) -lm
SOURCES := src/*.c
TARGET := bin/engine

.PHONY: all build run clean help

all: build

build:
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET) $(LIBS)

run: build
	./$(TARGET)

clean:
	rm -f $(TARGET)

help:
	@echo "Available targets:"
	@echo "  make build  - Compile the project"
	@echo "  make run    - Build and run the engine"
	@echo "  make clean  - Remove build artifacts"
	@echo "  make help   - Show this message"
