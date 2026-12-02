CC = gcc
CPPFLAGS += -D_POSIX_C_SOURCE=200809L
CFLAGS += -Wall -Wextra -Wpedantic -std=c11

.PHONY: all test clean

all: build/test_procmgr

build/test_procmgr: src/procmgr.c src/test_procmgr.c src/procmgr.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ src/procmgr.c src/test_procmgr.c $(LDLIBS)

build:
	mkdir -p $@

test: build/test_procmgr
	./build/test_procmgr

clean:
	rm -f build/test_procmgr
