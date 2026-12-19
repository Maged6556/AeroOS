# AeroOS architecture snapshot

This document describes the checked-in implementation, not the longer-term
design. The current tree is an early x86_64 kernel booted by Limine.

## Boot and trust boundaries

```mermaid
flowchart TD
    FW[BIOS or UEFI] --> L[Limine]
    L --> E[_start: Ring 0 entry]
    E --> I[GDT TSS and IDT setup]
    I --> K[kernel_main]
    K --> B[boot_caps CPUID and Limine framebuffer probe]
    K --> M[Limine memory map and bitmap PMM]
    K --> F[read-only USTAR initrd and VFS]
    K --> C[COM1 diagnostics]
    K --> P[polyglot ABI smoke calls]
    K --> U[polled framebuffer menu]
    I -. CPU exception .-> X[serial panic; double fault IST stack]
    K -. not wired at boot .-> F[aero.conf parser and defaults]
    U[Future Ring 3 applications] -. no syscall boundary yet .-> G[app_gate policy]
```

`entry.S` establishes a kernel stack and calls C code. The linker script places
text, read-only data, and writable data in separate ELF load segments. At
startup, `vmm_init` clones the active Limine PML4, preserves boot mappings, and
installs the new root. The initial VMM maps and unmaps 4 KiB pages in its
reserved PML4 slot and invalidates the local TLB entry. W^X enforcement,
large-page splitting, per-process roots, and SMP-safe TLB shootdowns are not
implemented.

The kernel installs exception gates for CPU vectors 0 through 31. A TSS
provides a dedicated IST stack for double faults. Maskable interrupts remain
disabled; keyboard and PS/2 mouse input are polled by the menu. There is no
Ring 3 transition, syscall interface, process address space, scheduler, or
user-pointer copy boundary. The bootstrap physical
page allocator tracks usable memory below 16 GiB with a bitmap and supplies
physical pages for the VMM root and page tables. The kernel mounts a
read-only USTAR archive from a Limine module and reads `/etc/aero.conf` through
a bounded VFS API. `aero_conf_parse` rejects malformed input and retains safe
defaults.

## Existing policy and IPC code

- `app_gate_admit` defaults to granting no capabilities. It has no identity
  database or policy source that can issue a nonzero grant.
- `kid_lock`, `deep_freeze`, display policy, and clipboard IPC are bounded C
  policy modules. They are not yet exposed through a user/kernel ABI.
- Clipboard callers must be trusted kernel code. Its cap mask, app identity,
  mode values, and validated kernel buffers must come from a future dispatcher.
- Rust is a `no_std` static library; C++ is freestanding with exceptions and
  RTTI disabled; the TSC helper is x86_64 assembly. The kernel calls their C ABI
  hooks during its boot smoke check.
- COM1 is the available early diagnostic path. Exception panics report the
  exception name, RIP, CR2, and error code; persistent crash records are not
  implemented.

## Optional feature path

```mermaid
flowchart LR
    CONF[aero.conf] --> PARSE[bounded parser]
    PARSE -->|valid| CFG[config snapshot]
    PARSE -->|invalid or absent| SAFE[safe defaults]
    CFG --> CAPS[probe capabilities]
    SAFE --> CAPS
    CAPS --> POLICY[resolve optional policy]
    POLICY --> FB[feature or documented fallback]
```

The parser already rejects malformed values, duplicate keys, and inputs larger
than 16 KiB. The boot path loads `/etc/aero.conf` from the initrd and falls
back to safe defaults if it is absent or invalid. A VMM smoke test maps a fresh
physical page, writes and reads a marker through the virtual address, then
unmaps it.

## Build and verification

`make test-host` exercises policy contracts on the host. `tools/verify.sh`
defines the intended ISO and QEMU matrix. An actual run requires the Rust target,
Limine binaries, QEMU, and OVMF. No physical hardware compatibility is claimed
until a result is recorded in [docs/HCL.md](docs/HCL.md).

`tools/aero-lint config/aero.conf` validates the current config format.
Application package manifests do not have a defined on-disk format yet, so the
linter does not claim to audit package permissions. `tools/fuzz-host.sh` runs
bounded deterministic malformed-input passes over the config parser and
clipboard API under ASan/UBSan; no USTAR or Arabic shaping parser exists yet.
