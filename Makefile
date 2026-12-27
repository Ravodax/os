CC ?= cc
CPPFLAGS += -D_XOPEN_SOURCE=700
CFLAGS ?= -O2
CFLAGS += -std=c11 -Wall -Wextra -Wpedantic -Werror
THREAD_FLAGS = -pthread

SOURCES := $(sort $(wildcard src/task*.c))
PROGRAMS := $(patsubst src/%.c,build/%,$(SOURCES))
HEADERS := $(wildcard src/*.h)

.PHONY: build clean lint test
build: $(PROGRAMS)

build/%: src/%.c $(HEADERS) | build-dir
	$(CC) $(CPPFLAGS) $(CFLAGS) $(THREAD_FLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)

.PHONY: build-dir
build-dir:
	mkdir -p build

clean:
	rm -rf build

lint:
	cppcheck --std=c11 --platform=unix64 --enable=warning,style,performance,portability --error-exitcode=1 $(CPPFLAGS) src tests

build/test_lab3: tests/test_lab3.c | build-dir
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)

test: build build/test_lab3
	timeout 30s ./build/test_lab3
