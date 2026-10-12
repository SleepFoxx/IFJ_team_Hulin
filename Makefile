CC = gcc

CFLAGS = -std=c17 -Wall -Wextra -Wpedantic -Isrc

TARGET = compiler
SRC = $(wildcard src/*.c)
HEADERS = $(wildcard src/*.h)

.PHONY: build check build-check format-check clean

build: $(TARGET)

$(TARGET): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(SRC) -o $@ 

check: format-check

format-check:
	clang-format --dry-run --Werror $(SRC) $(HEADERS)

build-check: check build

clean:
	rm -f $(TARGET)