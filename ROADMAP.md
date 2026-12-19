# AeroOS roadmap

Milestones describe dependencies and acceptance evidence. A feature is complete
only after its listed evidence is recorded; source files alone do not count as
working hardware or boot support.

## v0.1 — reproducible boot and policy contracts

- Install and pin the Rust toolchain and `x86_64-unknown-none` target.
- Build `make -j"$(nproc)" iso`; boot BIOS and UEFI QEMU cases.
- Load `aero.conf` through a Limine module, enforce the size/value limits, and
  retain safe defaults on missing or invalid input.
- Add IDT exception entries for at least `#PF`, `#GP`, and `#DF`; verify panic
  diagnostics and a dedicated double-fault stack.
- Current status: exception gates for vectors 0–31 and a TSS IST stack for
  `#DF` are installed. `tools/verify.sh` intentionally triggers `#UD` and checks
  the serial panic report. Boot-time `aero.conf` loading remains incomplete.
- Keep host tests for app admission, KID lock, Deep Freezer, display policy,
  clipboard, and configuration parsing passing under `-Werror`.
- Record each real machine test and fallback in the hardware compatibility
  list. Until then, mark real hardware as unverified.

**Exit evidence:** reproducible build log, BIOS/UEFI serial logs, host test
report, and documented hardware results or an explicit no-hardware-tested
status.

## v0.2 — memory, read-only files, and interrupt-safe input

- Current status: the Limine memory map is parsed, and a bitmap PMM allocates
  and frees 4 KiB pages from usable regions below 16 GiB. QEMU verifies a
  writable HHDM mapping and allocate/free round trip on BIOS and UEFI.
- Add kernel-stack guard pages and allocation boundary checks.
- Load a read-only initrd and expose a small VFS read interface for configuration
  and resources.
- Replace menu polling with interrupt-safe PS/2 input and a fixed ring buffer;
  keep parsing and command execution outside IRQ context.
- Extend the framebuffer menu into a console with dirty-rectangle updates and
  a serial/text fallback when no usable LFB exists.

**Exit evidence:** allocator boundary tests, malformed-initrd tests, QEMU input
logs, W^X/page-table checks, and an LFB fallback case.

## v0.3 — isolated applications

- Establish GDT/TSS, Ring 3 entry, per-process page tables, syscall entry, and
  validated copy-in/copy-out helpers.
- Add a small ELF loader and cooperative scheduler only after the isolation
  boundary is tested.
- Replace caller-provided capability masks with kernel-owned process grants;
  integrate app admission, clipboard IPC, and command dispatch with those grants.
- Add one virtual device at a time (starting with VirtIO block or console) and
  test its DMA and memory-map assumptions.

**Exit evidence:** user process cannot read kernel memory, denied syscalls fail
closed, malformed ELF inputs are rejected, and isolated test apps run in QEMU.

HDR/3D, broad binary compatibility, networking, audio, and desktop features
remain outside these milestones until boot, memory isolation, and device tests
are repeatable.
