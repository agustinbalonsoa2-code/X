CC ?= cc
CFLAGS ?= -O2 -g
FLAGS = -std=c17 -D_XOPEN_SOURCE=700 -Iinclude -Ibuild -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror
PREFIX ?= /usr/local
VERSION := $(shell awk '/^#define X_VERSION / {gsub(/"/, "", $$3); print $$3}' include/version.h)
CORE = $(wildcard src/*/*.c src/*/*/*.c)
xc: src/main.c $(CORE) include/x.h include/version.h src/codegen/x86_64/native.h build/runtime.h build/runtime-object.h
	$(CC) $(FLAGS) $(CFLAGS) src/main.c $(CORE) $(LDFLAGS) -o $@
build/runtime.h: runtime/linux-x86_64/runtime.asm Makefile
	mkdir -p build
	awk '{print "\"" $$0 "\\n\","}' $< > $@
build/linux-runtime.o: runtime/linux-x86_64/runtime.asm Makefile
	mkdir -p build
	nasm -DX_RUNTIME_OBJECT -f elf64 -o $@ $<
build/runtime-object.h: build/linux-runtime.o
	od -An -v -tu1 $< | awk '{for (i=1;i<=NF;i++) printf "%s,", $$i; print ""}' > $@
build/frontend: tests/frontend.c $(CORE) include/x.h src/codegen/x86_64/native.h build/runtime.h build/runtime-object.h
	$(CC) $(FLAGS) $(CFLAGS) tests/frontend.c $(CORE) $(LDFLAGS) -o $@
test: xc build/frontend
	./build/frontend
	CC="$(CC)" sh tests/run.sh
compat: xc
	mkdir -p build/compat
	ln -sfn ../../xc build/compat/zc
compat-test: compat
	sh tests/compat.sh
clean:
	rm -rf build xc
install: xc
	install -Dm755 xc "$(DESTDIR)$(PREFIX)/bin/xc"
.PHONY: test compat compat-test clean install

QEMU ?= qemu-system-x86_64
BOOT_SOURCE = examples/bare-metal
build/console-start.o: $(BOOT_SOURCE)/start.asm
	mkdir -p build
	nasm -f elf64 -o $@ $<
build/console-kernel.o: $(BOOT_SOURCE)/kernel.x xc
	./xc object $< --target=x86_64-none -o $@
build/console.elf: build/console-start.o build/console-kernel.o $(BOOT_SOURCE)/kernel.ld
	ld -m elf_x86_64 -T $(BOOT_SOURCE)/kernel.ld -o $@ build/console-start.o build/console-kernel.o
build/console.bin: build/console.elf
	objcopy -O binary $< $@
build/x-console.img: build/console.bin $(BOOT_SOURCE)/boot.asm scripts/boot-image.sh
	sh scripts/boot-image.sh build/console.bin $(BOOT_SOURCE)/boot.asm $@
boot-image: build/x-console.img
boot-run: boot-image
	@disk=$$(mktemp build/console-run.XXXXXX); test -n "$$disk" || exit 1; \
	trap 'rm -f "$$disk"' EXIT; \
	cp build/x-console.img "$$disk" || exit 1; \
	"$(QEMU)" -machine pc -m 32M -display none -monitor none -nic none -serial stdio -no-reboot -drive "file=$$disk,format=raw,if=ide" -device isa-debug-exit,iobase=0xf4,iosize=4; \
	status=$$?; test "$$status" -eq 0 || test "$$status" -eq 33
boot-test: boot-image
	python3 tests/boot.py "$(QEMU)" build/x-console.img
.PHONY: boot-image boot-run boot-test

X_TARNIX_SRC ?= $(TARNIX_SRC)
build/xhello.o: examples/tarnix-module/hello.x xc
	./xc object $< --target=x86_64-tarnix --module-name xhello -o $@
tarnix-module: build/xhello.o
tarnix-test: tarnix-module
	@test -n "$(X_TARNIX_SRC)" || { echo 'Set X_TARNIX_SRC to a Tarnix OS source directory.' >&2; exit 1; }
	python3 tests/tarnix.py --source "$(X_TARNIX_SRC)" --module build/xhello.o --qemu "$(QEMU)" --log build/tarnix-build.log
.PHONY: tarnix-module tarnix-test

RELEASE_ARCHIVE = build/x-$(VERSION)-x86_64-linux.tar.gz
dist: xc
	sh scripts/package.sh "$(VERSION)" "$(RELEASE_ARCHIVE)"
	cd build && sha256sum "$(notdir $(RELEASE_ARCHIVE))" > "$(notdir $(RELEASE_ARCHIVE)).sha256"
release-artifacts: dist boot-image
	cd build && sha256sum "$(notdir $(RELEASE_ARCHIVE))" x-console.img > SHA256SUMS
dist-test: dist
	sh tests/package.sh "$(RELEASE_ARCHIVE)" "$(VERSION)"
robustness-test: xc
	python3 tests/robustness.py ./xc
.PHONY: dist release-artifacts dist-test robustness-test
