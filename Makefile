CC = gcc

CFLAGS = -std=c17 -Wall -Wextra -Wpedantic -Isrc

TARGET = compiler
SRC = $(wildcard src/*.c)
HEADERS = $(wildcard src/*.h)

.PHONY: build check build-check format-check clean

build: $(TARGET)

$(TARGET): $(SRC) $(HEADERS)
	@if [ -z "$(SRC)" ]; then \
		echo "No source files found in src/. Skipping build."; \
	else \
		$(CC) $(CFLAGS) $(SRC) -o $@; \
	fi

check: format-check

format-check:
	clang-format --dry-run --Werror $(SRC) $(HEADERS)

build-check: check build

clean:
	rm -f $(TARGET)