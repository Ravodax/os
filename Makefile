CC ?= cc
CPPFLAGS += -D_XOPEN_SOURCE=700
CFLAGS ?= -O2
CFLAGS += -std=c11 -Wall -Wextra -Wpedantic -Werror
THREAD_FLAGS = -pthread

SOURCES := $(sort $(wildcard src/task*.c))
PROGRAMS := $(patsubst src/%.c,build/%,$(SOURCES))
HEADERS := $(wildcard src/*.h)

.PHONY: build clean
build: $(PROGRAMS)

build/%: src/%.c $(HEADERS) | build-dir
	$(CC) $(CPPFLAGS) $(CFLAGS) $(THREAD_FLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)

.PHONY: build-dir
build-dir:
	mkdir -p build

clean:
	rm -rf build
