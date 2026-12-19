# AeroOS

AeroOS is an experimental, freestanding x86_64 kernel project. Limine loads
the kernel, which initializes an IDT and TSS, reports basic boot capabilities,
runs C, C++, Rust, and assembly ABI smoke checks, and displays an interactive
framebuffer menu. Several bounded policy modules are also present, but they
are not yet connected to user processes or a syscall interface.

This repository describes the implementation as it exists today. It does not
claim to be a complete operating system or to support physical hardware yet.

## Current status

- x86_64 kernel entry and linker layout, booted through Limine.
- IDT exception handlers and a dedicated double-fault stack.
- Limine memory-map parsing and a physical page allocator, capped at 16 GiB.
- Initial VMM that clones the boot PML4 and maps/unmaps 4 KiB pages in a
  reserved virtual address range; it does not yet provide process isolation.
- Read-only USTAR initrd and VFS; boot loads `aero.conf` from `/etc`.
- PCI bus enumeration with VMware vendor-device counting; enumeration is not
  the same as having a driver for every device.
- Early COM1 serial diagnostics and boot capability probes.
- Framebuffer menu with keyboard navigation and PS/2 mouse input polling.
- Freestanding C and C++, a `no_std` Rust static library, and x86_64 assembly.
- Host-side contract tests for policy, clipboard, and configuration code.
- A bounded configuration parser loaded from a read-only initrd with safe
  defaults when the module or configuration is invalid.
- No Ring 3 applications, syscall interface, process isolation, scheduler,
  or writable filesystem yet.
- The menu is a kernel interface, not a user-space desktop or application suite.
- No physical hardware has been tested; see [docs/HCL.md](docs/HCL.md).

For the implementation boundaries and boot flow, see
[ARCHITECTURE.md](ARCHITECTURE.md). Planned milestones and their acceptance
evidence are in [ROADMAP.md](ROADMAP.md).

Release snapshots, artifact checksums, and the tested rebuild environment are
recorded in [docs/ARCHIVE.md](docs/ARCHIVE.md). The current milestone is
archived as a reproducible reference; this does not mark the project frozen.

## Build requirements

Building the kernel requires a C compiler, C++ compiler, GNU binutils, Cargo,
and the Rust 1.100.1 `x86_64-unknown-none` toolchain pinned in
`rust-toolchain.toml`. Building a bootable ISO additionally
requires the Limine binary release files, `xorriso`, and Limine's `limine`
installer executable. The Makefile expects Limine files under
`third_party/limine` by default; set `LIMINE_DIR` and, if needed, `LIMINE_EFI`
to use another location.

## Build and run checks

```sh
# Build the kernel
make

# Build the bootable ISO
make iso

# Run host-side contract checks
make test-host

# Validate the sample configuration
tools/aero-lint config/aero.conf
```

`make iso` produces `aero-os.iso`. `tools/verify.sh` runs the ISO build,
host checks, BIOS and UEFI QEMU boot cases, and an intentional panic diagnostic
case. It also requires QEMU and OVMF firmware images. Run it with:

```sh
tools/verify.sh
```

The script writes logs and its report under `build/`. The deterministic
malformed-input harness is available as `tools/fuzz-host.sh`.

## Configuration

The sample file is [config/aero.conf](config/aero.conf). It documents options
accepted by the current bounded parser. The kernel loads this file from the
initrd during boot and keeps safe defaults if it is absent or invalid. See
[docs/HCL.md](docs/HCL.md) for the physical hardware test record.

## License and third-party code

No project-wide license is specified in this repository. Limine source and
license information is documented in [third_party/limine/SOURCE.md](third_party/limine/SOURCE.md).
