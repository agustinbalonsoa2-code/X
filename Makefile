CC ?= cc
CFLAGS ?= -O2 -g
FLAGS = -std=c17 -D_XOPEN_SOURCE=700 -Iinclude -Ibuild -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror
PREFIX ?= /usr/local
CORE = $(wildcard src/*/*.c src/*/*/*.c)
zc: src/main.c $(CORE) include/z.h build/runtime.h
	$(CC) $(FLAGS) $(CFLAGS) src/main.c $(CORE) $(LDFLAGS) -o $@
build/runtime.h: runtime/linux-x86_64/runtime.asm Makefile
	mkdir -p build
	awk '{print "\"" $$0 "\\n\","}' $< > $@
build/frontend: tests/frontend.c $(CORE) include/z.h build/runtime.h
	$(CC) $(FLAGS) $(CFLAGS) tests/frontend.c $(CORE) $(LDFLAGS) -o $@
test: zc build/frontend
	./build/frontend
	CC="$(CC)" sh tests/run.sh
clean:
	rm -rf build zc
install: zc
	install -Dm755 zc "$(DESTDIR)$(PREFIX)/bin/zc"
.PHONY: test clean install
