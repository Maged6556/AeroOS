# Agent snapshot ABI

`agent_snap_t` is a 64-byte, 64-byte-aligned C ABI record. The `seq` field is
at byte offset 8 and is reserved for a sequence counter. C compile-time checks
and the Rust `repr(C, align(64))` mirror guard the size and alignment. The
current kernel does not publish or consume snapshots, so no seqlock read/write
protocol is implemented yet; users must not treat `seq` as proof of a coherent
snapshot until that protocol is added.

Changes to field order, width, or alignment require updating both declarations
and the ABI checks together.
