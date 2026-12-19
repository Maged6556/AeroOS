CC ?= gcc
HOSTCC ?= cc
CXX ?= g++
AS := $(CC)
LD ?= ld
CARGO ?= cargo
RUST_TARGET ?= x86_64-unknown-none
RUSTFLAGS ?= -C code-model=kernel -C no-redzone=yes -C target-cpu=x86-64
# Stable ISO metadata timestamp; override when producing a dated development image.
SOURCE_DATE_EPOCH ?= 1767225600
export SOURCE_DATE_EPOCH

CFLAGS := -ffreestanding -fno-stack-protector -fno-pie -march=x86-64 -mcmodel=kernel -fno-unwind-tables -fno-asynchronous-unwind-tables -mno-red-zone -Wall -Wextra -Werror -O2 -Isrc
CXXFLAGS := -ffreestanding -fno-stack-protector -fno-pie -march=x86-64 -mcmodel=kernel -mno-red-zone -fno-exceptions -fno-rtti -fno-use-cxa-atexit -fno-unwind-tables -fno-asynchronous-unwind-tables -Wall -Wextra -Werror -O2 -Isrc
LDFLAGS := -nostdlib -static -z noexecstack -T linker.ld
ASFLAGS := -ffreestanding -fno-stack-protector -fno-pie -mno-red-zone -Wa,--noexecstack
HOST_CFLAGS := -std=c11 -Wall -Wextra -Werror -O2 -Isrc

LIMINE_DIR ?= third_party/limine
LIMINE_EFI ?= $(LIMINE_DIR)/BOOTX64.EFI
ISO_STAGE := build/iso-root
RUST_DIR := rust/aero_core
RUST_LIB := $(RUST_DIR)/target/$(RUST_TARGET)/release/libaero_core.a

C_SRCS := $(wildcard src/*/*.c)
C_OBJS := $(C_SRCS:.c=.o)
CXX_SRCS := $(wildcard src/cxx/*.cpp)
CXX_OBJS := $(CXX_SRCS:.cpp=.o)
ASM_SRCS := $(wildcard src/*/*.S)
ASM_OBJS := $(ASM_SRCS:.S=.o)
OBJS := $(ASM_OBJS) $(C_OBJS) $(CXX_OBJS)
KERNEL := aero-kernel
ISO := aero-os.iso
PANIC_KERNEL := build/aero-kernel-panic
PANIC_ISO := build/aero-panic-test.iso
EXCEPTION_KERNEL := build/aero-kernel-exception-test
EXCEPTION_ISO := build/aero-exception-test.iso
INITRD_ARCHIVE := build/aero-initrd.tar

.PHONY: all iso clean rust-lib test-host panic-test-iso exception-test-iso

all: $(KERNEL)

$(KERNEL): $(OBJS) $(RUST_LIB) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJS) $(RUST_LIB)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

src/core/kernel.o: src/abi/polyglot_abi.h src/core/aero_conf.h src/core/panic.h src/arch/interrupts.h
src/arch/interrupts.o: src/arch/interrupts.h src/core/panic.h
src/core/kernel.o: src/arch/boot_modules.h src/fs/vfs.h src/mm/pmm.h
src/sys/deep_freeze.o: src/ipc/clip_ipc.h
src/ipc/clip_ipc.o: src/ipc/clip_ipc.h src/sec/app_gate.h
src/sec/app_gate.o: src/sec/app_gate.h

src/cxx/%.o: src/cxx/%.cpp src/abi/polyglot_abi.h
	$(CXX) $(CXXFLAGS) -c -o $@ $<

%.o: %.S
	$(AS) $(ASFLAGS) -c -o $@ $<

rust-lib: $(RUST_LIB)

HOST_TEST := build/host-contracts
HOST_TEST_SRCS := tests/host/contracts.c src/sec/app_gate.c src/ui/kid_lock.c \
		  src/sys/deep_freeze.c src/core/display_policy.c src/core/aero_conf.c \
		  src/ipc/clip_ipc.c src/fs/vfs.c

$(HOST_TEST): $(HOST_TEST_SRCS) src/ipc/agent_ipc.h src/ipc/clip_ipc.h \
		  src/sec/app_gate.h src/sys/deep_freeze.h src/ui/kid_lock.h \
		  src/core/aero_conf.h src/core/display_policy.h src/fs/vfs.h
	@mkdir -p build
	$(HOSTCC) $(HOST_CFLAGS) -o $@ $(HOST_TEST_SRCS)

test-host: $(HOST_TEST)
	./$(HOST_TEST)

$(RUST_LIB): $(RUST_DIR)/Cargo.toml $(RUST_DIR)/src/lib.rs
	@command -v "$(CARGO)" >/dev/null 2>&1 || { echo "Rust toolchain missing: install cargo/rustc and target $(RUST_TARGET)" >&2; exit 127; }
	RUSTFLAGS="$(RUSTFLAGS)" $(CARGO) build --locked --manifest-path $(RUST_DIR)/Cargo.toml --release --target $(RUST_TARGET)
	@test -f "$@" || { echo "Rust build did not produce $@" >&2; exit 1; }

$(INITRD_ARCHIVE): config/aero.conf config/os-release
	rm -rf build/initrd-root
	mkdir -p build/initrd-root/etc
	cp config/aero.conf build/initrd-root/etc/aero.conf
	cp config/os-release build/initrd-root/etc/os-release
	tar --format=ustar --sort=name --mtime='UTC 1970-01-01' --owner=0 --group=0 --numeric-owner -C build/initrd-root -cf $@ etc

iso: $(KERNEL) $(INITRD_ARCHIVE)
	@test -f "$(LIMINE_DIR)/limine-bios-cd.bin" || { echo "missing $(LIMINE_DIR)/limine-bios-cd.bin; set LIMINE_DIR to a Limine binary release" >&2; exit 1; }
	@test -f "$(LIMINE_DIR)/limine-uefi-cd.bin" || { echo "missing $(LIMINE_DIR)/limine-uefi-cd.bin; set LIMINE_DIR to a Limine binary release" >&2; exit 1; }
	@test -f "$(LIMINE_DIR)/limine-bios.sys" || { echo "missing $(LIMINE_DIR)/limine-bios.sys; set LIMINE_DIR to a Limine binary release" >&2; exit 1; }
	@test -f "$(LIMINE_EFI)" || { echo "missing $(LIMINE_EFI); set LIMINE_EFI to Limine BOOTX64.EFI" >&2; exit 1; }
	@test -x "$(LIMINE_DIR)/limine" || { echo "missing executable $(LIMINE_DIR)/limine (needed for BIOS installation)" >&2; exit 1; }
	rm -rf $(ISO_STAGE)
	mkdir -p $(ISO_STAGE)/boot/limine $(ISO_STAGE)/EFI/BOOT
	cp $(KERNEL) $(ISO_STAGE)/boot/aero-kernel
	cp $(INITRD_ARCHIVE) $(ISO_STAGE)/boot/aero-initrd.tar
	cp config/aero.conf $(ISO_STAGE)/boot/aero.conf
	cp iso/boot/limine/limine.conf $(ISO_STAGE)/boot/limine/limine.conf
	cp $(LIMINE_DIR)/limine-bios-cd.bin $(ISO_STAGE)/boot/limine/
	cp $(LIMINE_DIR)/limine-uefi-cd.bin $(ISO_STAGE)/boot/limine/
	cp $(LIMINE_DIR)/limine-bios.sys $(ISO_STAGE)/boot/limine/
	cp $(LIMINE_EFI) $(ISO_STAGE)/EFI/BOOT/BOOTX64.EFI
	xorriso -as mkisofs -R -r -J --set_all_file_dates $(SOURCE_DATE_EPOCH) -b boot/limine/limine-bios-cd.bin -no-emul-boot -boot-load-size 4 -boot-info-table -hfsplus -apm-block-size 2048 --efi-boot boot/limine/limine-uefi-cd.bin -efi-boot-part --efi-boot-image --protective-msdos-label $(ISO_STAGE)/ -o $(ISO)
	$(LIMINE_DIR)/limine bios-install $(ISO)

build/kernel-panic-test.o: src/core/kernel.c src/core/panic.h src/abi/polyglot_abi.h src/arch/interrupts.h
	@mkdir -p build
	$(CC) $(CFLAGS) -DAERO_PANIC_TEST -c -o $@ $<

$(PANIC_KERNEL): $(filter-out src/core/kernel.o,$(OBJS)) build/kernel-panic-test.o $(RUST_LIB) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(filter-out src/core/kernel.o,$(OBJS)) build/kernel-panic-test.o $(RUST_LIB)

panic-test-iso: iso $(PANIC_KERNEL)
	rm -rf build/panic-iso-root
	cp -a $(ISO_STAGE) build/panic-iso-root
	cp $(PANIC_KERNEL) build/panic-iso-root/boot/aero-kernel
	xorriso -as mkisofs -R -r -J -b boot/limine/limine-bios-cd.bin -no-emul-boot -boot-load-size 4 -boot-info-table -hfsplus -apm-block-size 2048 --efi-boot boot/limine/limine-uefi-cd.bin -efi-boot-part --efi-boot-image --protective-msdos-label build/panic-iso-root/ -o $(PANIC_ISO)
	$(LIMINE_DIR)/limine bios-install $(PANIC_ISO)

build/kernel-exception-test.o: src/core/kernel.c src/core/panic.h src/abi/polyglot_abi.h src/arch/interrupts.h
	@mkdir -p build
	$(CC) $(CFLAGS) -DAERO_EXCEPTION_TEST -c -o $@ $<

$(EXCEPTION_KERNEL): $(filter-out src/core/kernel.o,$(OBJS)) build/kernel-exception-test.o $(RUST_LIB) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(filter-out src/core/kernel.o,$(OBJS)) build/kernel-exception-test.o $(RUST_LIB)

exception-test-iso: iso $(EXCEPTION_KERNEL)
	rm -rf build/exception-iso-root
	cp -a $(ISO_STAGE) build/exception-iso-root
	cp $(EXCEPTION_KERNEL) build/exception-iso-root/boot/aero-kernel
	xorriso -as mkisofs -R -r -J -b boot/limine/limine-bios-cd.bin -no-emul-boot -boot-load-size 4 -boot-info-table -hfsplus -apm-block-size 2048 --efi-boot boot/limine/limine-uefi-cd.bin -efi-boot-part --efi-boot-image --protective-msdos-label build/exception-iso-root/ -o $(EXCEPTION_ISO)
	$(LIMINE_DIR)/limine bios-install $(EXCEPTION_ISO)

clean:
	rm -f $(OBJS) $(KERNEL) $(ISO)
	rm -f $(PANIC_KERNEL) build/kernel-panic-test.o $(PANIC_ISO)
	rm -f $(EXCEPTION_KERNEL) build/kernel-exception-test.o $(EXCEPTION_ISO)
	rm -f $(HOST_TEST)
	rm -rf $(ISO_STAGE)
	rm -rf build/panic-iso-root
	rm -rf build/exception-iso-root
	rm -rf build/initrd-root
	rm -f $(INITRD_ARCHIVE)
	rm -rf $(RUST_DIR)/target
