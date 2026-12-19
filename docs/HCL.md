# AeroOS hardware compatibility list

Only record a row after booting the named physical machine. QEMU results belong
in verification reports and do not count as hardware compatibility results.

| Date | Machine / board | CPU | Firmware mode | GPU / display | LFB | Memory map | IOMMU | Result / fallback | Log or report |
|---|---|---|---|---|---|---|---|---|---|
| — | No physical hardware tested yet | — | — | — | — | — | — | Unverified | — |

For each test, record whether the kernel reached `kernel_main`, which capability
probes were known or unknown, whether serial fallback was needed, and any
firmware settings changed. Do not mark a capability available based on a model
name alone; attach the captured boot log.
