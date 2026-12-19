#![no_std]

use core::panic::PanicInfo;

extern "C" {
    fn aero_panic(reason: *const u8, rip: u64, cr2: u64, error_code: u64) -> !;
}

#[repr(C, align(64))]
#[allow(dead_code)]
struct AgentSnapAbi {
    magic: u32,
    version: u32,
    seq: u64,
    tsc_now: u64,
    frame_ms_x100: u32,
    dirty_rect_count: u32,
    dirty_full_pct: u32,
    fw_dropped: u32,
    session_rem_sec: u32,
    game_mode_active: u8,
    kid_mode_active: u8,
    freeze_state: u8,
    alert_kind: u8,
    lockout_active: u8,
    reserved: [u8; 11],
}

const _: () = {
    assert!(core::mem::size_of::<AgentSnapAbi>() == 64);
    assert!(core::mem::align_of::<AgentSnapAbi>() == 64);
};

#[no_mangle]
pub extern "C" fn aero_rust_abi_version() -> u32 {
    1
}

#[inline]
unsafe fn byte_at(buf: *const u8, index: u32) -> u8 {
    // SAFETY: the caller validates the non-null buffer and bounds before reading.
    unsafe { buf.add(index as usize).read() }
}

#[inline]
fn is_continuation(byte: u8) -> bool {
    (byte & 0xc0) == 0x80
}

#[no_mangle]
pub extern "C" fn aero_rust_validate_utf8_len(buf: *const u8, len: u32) -> i32 {
    if len == 0 {
        return 0;
    }
    if buf.is_null() {
        return -1;
    }

    let mut i = 0u32;
    while i < len {
        // SAFETY: i is strictly less than len and buf was checked non-null.
        let first = unsafe { byte_at(buf, i) };
        if first <= 0x7f {
            i += 1;
            continue;
        }

        let remaining = len - i;
        if (0xc2..=0xdf).contains(&first) {
            if remaining < 2 {
                return -1;
            }
            // SAFETY: remaining >= 2.
            if !is_continuation(unsafe { byte_at(buf, i + 1) }) {
                return -1;
            }
            i += 2;
        } else if (0xe0..=0xef).contains(&first) {
            if remaining < 3 {
                return -1;
            }
            // SAFETY: remaining >= 3.
            let second = unsafe { byte_at(buf, i + 1) };
            // SAFETY: remaining >= 3.
            let third = unsafe { byte_at(buf, i + 2) };
            if !is_continuation(third)
                || (first == 0xe0 && !(0xa0..=0xbf).contains(&second))
                || (first == 0xed && !(0x80..=0x9f).contains(&second))
                || ((first != 0xe0 && first != 0xed) && !is_continuation(second))
            {
                return -1;
            }
            i += 3;
        } else if (0xf0..=0xf4).contains(&first) {
            if remaining < 4 {
                return -1;
            }
            // SAFETY: remaining >= 4.
            let second = unsafe { byte_at(buf, i + 1) };
            // SAFETY: remaining >= 4.
            let third = unsafe { byte_at(buf, i + 2) };
            // SAFETY: remaining >= 4.
            let fourth = unsafe { byte_at(buf, i + 3) };
            if !is_continuation(third)
                || !is_continuation(fourth)
                || (first == 0xf0 && !(0x90..=0xbf).contains(&second))
                || (first == 0xf4 && !(0x80..=0x8f).contains(&second))
                || ((first != 0xf0 && first != 0xf4) && !is_continuation(second))
            {
                return -1;
            }
            i += 4;
        } else {
            return -1;
        }
    }

    0
}

#[panic_handler]
fn panic(_info: &PanicInfo) -> ! {
    // Keep the fatal path allocation-free; this entry has no exception frame.
    unsafe { aero_panic(b"Rust panic\0".as_ptr(), 0, 0, 0) }
}
