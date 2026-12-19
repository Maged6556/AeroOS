# AeroOS release archive

This document preserves the state and reconstruction path for published
milestones. A release tag identifies source; its GitHub Release keeps the boot
image and checksum beside that source. Downloaded ISO files should be checked
against the published SHA-256 before booting.

## v0.1.9 reference snapshot

- Source tag: `v0.1.9` (archive/rebuild maintenance milestone)
- Previous kernel milestone: `v0.1.8` (commit `fba2568`)
- Release: <https://github.com/Maged6556/AeroOS/releases/tag/v0.1.9>
- Boot image: `aero-os.iso`
- Image SHA-256: recorded in [`releases/v0.1.9/SHA256SUMS`](../releases/v0.1.9/SHA256SUMS)
  and attached to the GitHub Release
- Boot scope: BIOS and UEFI through Limine; QEMU verification passed for BIOS,
  UEFI, 32 MiB without VGA, panic diagnostics, invalid-opcode handling, host
  contracts, and the 4 KiB VMM map/unmap check.
- Hardware scope: no physical machine support is claimed or tested.

## Rebuild the reference source

Use a clean checkout and the release tag:

```sh
git clone https://github.com/Maged6556/AeroOS.git
cd AeroOS
git checkout v0.1.9
sha256sum -c third_party/limine/release.sha256
```

Obtain the Limine v12.12.0 binary release archive recorded in
[`third_party/limine/SOURCE.md`](../third_party/limine/SOURCE.md), save it as
`limine-binary.tar.xz` in the repository root, verify it, and extract it:

```sh
curl --fail --location --output limine-binary.tar.xz \\
  https://github.com/limine-bootloader/limine/releases/download/v12.12.0/limine-binary.tar.xz
sha256sum -c third_party/limine/release.sha256
mkdir -p third_party/limine
tar -xJf limine-binary.tar.xz --strip-components=1 -C third_party/limine
make -C third_party/limine
```

Install Rust 1.100.1 with the target pinned by `rust-toolchain.toml`, plus GCC,
G++, GNU binutils, GNU Make, tar, xorriso, QEMU, and OVMF for the full test
matrix.
Build and check:

```sh
make -j2 iso
make test-host
tools/verify.sh
sha256sum aero-os.iso
```

The tested host tool versions for the v0.1.8 kernel image were GCC/G++ 15.2.0,
GNU binutils 2.46, QEMU 10.2.1, and xorriso 1.5.6. Rust and its target are
pinned in-tree, and Rust dependencies are locked. The ISO and its checksum are
preserved in the GitHub Release, so a future toolchain outage does not remove
the usable boot image.

The build fixes the ISO timestamp and all in-image file dates using
`SOURCE_DATE_EPOCH`. Two consecutive builds with the recorded tool versions
produced the same SHA-256. Cross-version and cross-host reproducibility has not
been demonstrated; use the preserved release artifact when byte-for-byte
identity matters.

## Repository and handoff policy

- `main` contains reviewed, bootable milestones. Work in progress belongs on
  short-lived topic branches; unrelated UI or policy experiments should use
  separate repositories when they would obscure kernel history.
- Every milestone tag is immutable and accompanied by release notes, the ISO,
  and its SHA-256 checksum.
- Release notes state what QEMU verified and what hardware remains untested.
- This archive is a handoff point, not an instruction to freeze AeroOS. A
  maintainer may continue from the latest tag or explicitly declare the project
  frozen in a future release.
