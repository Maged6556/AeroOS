# AeroOS roadmap

Milestones describe dependencies and acceptance evidence. A feature is complete
only after its listed evidence is recorded; source files alone do not count as
working hardware or boot support.

## v0.1 — reproducible boot and policy contracts

- Install and pin the Rust toolchain and `x86_64-unknown-none` target.
- Build `make -j"$(nproc)" iso`; boot BIOS and UEFI QEMU cases.
- Load `aero.conf` through a read-only USTAR VFS, enforce the size/value
  limits, and retain safe defaults on missing or invalid input.
- Add IDT exception entries for at least `#PF`, `#GP`, and `#DF`; verify panic
  diagnostics and a dedicated double-fault stack.
- Current status: exception gates for vectors 0–31 and a TSS IST stack for
  `#DF` are installed. `tools/verify.sh` intentionally triggers `#UD` and checks
  the serial panic report. Boot now reads `aero.conf` from `/etc` in the initrd.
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
- Current status: an initial VMM clones Limine's active PML4, preserving boot
  mappings, and maps/unmaps 4 KiB pages in a reserved slot. BIOS, UEFI, and
  32 MiB QEMU boots verify the mapping round trip. W^X, guard pages, large-page
  splitting, per-process roots, and SMP TLB coordination remain future work.
- Add kernel-stack guard pages and allocation boundary checks.
- Expand the read-only VFS beyond the current USTAR boot archive.
- Current status: PCI configuration space is enumerated at boot and VMware
  vendor devices are counted. This discovers hardware; it does not bind a
  device driver yet. Bring-up target: VMware virtual display, storage, network,
  and input, followed by VirtIO devices for portable QEMU testing.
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

## Desktop product direction

The long-term target is one coherent desktop OS that reduces the daily-use
gaps listed by the project owner. These goals require a complete userland,
driver model, and application ecosystem; they are not claims about the current
kernel.

- Curated native application packages with one signed format and graphical
  install/update flow.
- Native browser, file manager, office/document tools, media tools, settings,
  and accessibility controls; terminal remains an optional advanced tool.
- Linux ELF and syscall compatibility as a staged target for existing open
  software and gaming runtimes. Compatibility depends on each app and driver.
- No promise to run vendor-blocked kernel anti-cheat, Adobe, AutoCAD, or other
  proprietary software without official vendor support and licensing.
- Hardware work starts with documented VirtIO devices and ACPI power/display
  services, then expands through open driver interfaces and real-device tests.
- Display milestones include multi-monitor layout, per-display scale, color
  management, and HDR only when the renderer and hardware path can validate it.
- Release images grow when the OS can install and run useful applications;
  ISO size alone is not an acceptance measure.
