#!/usr/bin/env bash
set -uo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"
mkdir -p build
REPORT="${VERIFY_REPORT:-build/verify-report.txt}"
: > "$REPORT"
exec > >(tee -a "$REPORT") 2>&1

fail() {
    echo "VERIFY FAILED: $*"
    exit 1
}

echo "AeroOS verification started: $(date -u '+%Y-%m-%dT%H:%M:%SZ')"
echo "Report: $REPORT"

make -j"$(nproc)" iso || fail "make iso failed; see build output above"
make test-host || fail "host contract tests failed"

QEMU="${QEMU:-qemu-system-x86_64}"
command -v "$QEMU" >/dev/null 2>&1 || fail "QEMU executable not found: $QEMU"
command -v timeout >/dev/null 2>&1 || fail "timeout utility is required"

OVMF_CODE="${OVMF_CODE:-}"
if [[ -z "$OVMF_CODE" ]]; then
    for candidate in /usr/share/OVMF/OVMF_CODE_4M.fd \
                     /usr/share/OVMF/OVMF_CODE.fd \
                     /usr/share/edk2/x64/OVMF_CODE.4m.fd; do
        if [[ -f "$candidate" ]]; then OVMF_CODE="$candidate"; break; fi
    done
fi
[[ -n "$OVMF_CODE" && -f "$OVMF_CODE" ]] || \
    fail "OVMF code image not found; set OVMF_CODE to run the UEFI case"

OVMF_VARS="${OVMF_VARS:-}"
if [[ -z "$OVMF_VARS" ]]; then
    for candidate in /usr/share/OVMF/OVMF_VARS_4M.fd \
                     /usr/share/OVMF/OVMF_VARS.fd \
                     /usr/share/edk2/x64/OVMF_VARS.4m.fd; do
        if [[ -f "$candidate" ]]; then OVMF_VARS="$candidate"; break; fi
    done
fi
[[ -n "$OVMF_VARS" && -f "$OVMF_VARS" ]] || \
    fail "OVMF variables image not found; set OVMF_VARS to run the UEFI case"
OVMF_VARS_COPY="build/OVMF_VARS.verify.fd"
cp "$OVMF_VARS" "$OVMF_VARS_COPY" || fail "could not copy OVMF variables image"

run_case() {
    local name="$1"
    shift
    local log="build/qemu-${name}.serial.log"
    local rc
    local memory=128M
    [[ "$name" == lowmem-no-vga ]] && memory=32M
    rm -f "$log"
    echo "QEMU case: $name"
    timeout --foreground 15s "$QEMU" -machine q35 -m "$memory" -cdrom aero-os.iso \
        -boot order=d -display none -monitor none -no-reboot -no-shutdown \
        -serial "file:$log" "$@"
    rc=$?
    if ! grep -q 'AeroOS: kernel_main reached' "$log" 2>/dev/null; then
        echo "QEMU exit status: $rc"
        [[ -f "$log" ]] && cat "$log"
        fail "$name did not reach kernel_main; serial log: $log"
    fi
    if ! grep -q 'AeroOS: polyglot C ABI ready' "$log"; then
        cat "$log"
        fail "$name did not pass the polyglot ABI boot check"
    fi
    if ! grep -q 'AeroOS: PMM allocate/free check passed' "$log"; then
        cat "$log"
        fail "$name did not pass the physical memory allocator check"
    fi
    if ! grep -q 'AeroOS: VMM map/unmap check passed' "$log"; then
        cat "$log"
        fail "$name did not pass the virtual memory map/unmap check"
    fi
    if ! grep -q 'AeroOS: config loaded from read-only initrd' "$log"; then
        cat "$log"
        fail "$name did not load configuration through the read-only VFS"
    fi
    if ! grep -Eq 'AeroOS: PCI devices discovered=[1-9][0-9]*' "$log"; then
        cat "$log"
        fail "$name did not discover PCI devices"
    fi
    [[ "$rc" -eq 124 ]] || fail "$name QEMU exited unexpectedly with status $rc"
    echo "PASS: $name (QEMU exit $rc; bounded timeout is expected after kernel halt)"
    cat "$log"
}

run_case bios
run_case uefi \
    -drive "if=pflash,format=raw,readonly=on,file=$OVMF_CODE" \
    -drive "if=pflash,format=raw,file=$OVMF_VARS_COPY"
run_case lowmem-no-vga -vga none

make panic-test-iso || fail "could not build intentional panic-test ISO"
PANIC_LOG="build/qemu-panic.serial.log"
PANIC_ISO="build/aero-panic-test.iso"
rm -f "$PANIC_LOG"
timeout --foreground 15s "$QEMU" -machine q35 -m 128M \
    -cdrom "$PANIC_ISO" -boot order=d -display none -monitor none \
    -no-reboot -no-shutdown -serial "file:$PANIC_LOG"
PANIC_RC=$?
if ! grep -q 'AeroOS PANIC: intentional panic test' "$PANIC_LOG" 2>/dev/null || \
   ! grep -q 'RIP=0x0000000000000000 CR2=0x0000000000000000 err_code=0x0000000000000000' "$PANIC_LOG" 2>/dev/null; then
    echo "QEMU panic-test exit status: $PANIC_RC"
    [[ -f "$PANIC_LOG" ]] && cat "$PANIC_LOG"
    fail "intentional panic diagnostic was not printed; serial log: $PANIC_LOG"
fi
[[ "$PANIC_RC" -eq 124 ]] || fail "panic-test QEMU exited unexpectedly with status $PANIC_RC"
echo "PASS: intentional panic printed reason, RIP, CR2, and error code"
cat "$PANIC_LOG"

make exception-test-iso || fail "could not build intentional exception-test ISO"
EXCEPTION_LOG="build/qemu-exception.serial.log"
EXCEPTION_ISO="build/aero-exception-test.iso"
rm -f "$EXCEPTION_LOG"
timeout --foreground 15s "$QEMU" -machine q35 -m 128M \
    -cdrom "$EXCEPTION_ISO" -boot order=d -display none -monitor none \
    -no-reboot -no-shutdown -serial "file:$EXCEPTION_LOG"
EXCEPTION_RC=$?
if ! grep -q 'AeroOS PANIC: Invalid opcode' "$EXCEPTION_LOG" 2>/dev/null || \
   ! grep -Eq 'RIP=0x[0-9a-fA-F]{16}' "$EXCEPTION_LOG" 2>/dev/null; then
    echo "QEMU exception-test exit status: $EXCEPTION_RC"
    [[ -f "$EXCEPTION_LOG" ]] && cat "$EXCEPTION_LOG"
    fail "invalid-opcode exception was not reported through the IDT"
fi
[[ "$EXCEPTION_RC" -eq 124 ]] || fail "exception-test QEMU exited unexpectedly with status $EXCEPTION_RC"
echo "PASS: invalid-opcode exception printed a panic diagnostic"
cat "$EXCEPTION_LOG"

echo "AeroOS verification passed: $(date -u '+%Y-%m-%dT%H:%M:%SZ')"
