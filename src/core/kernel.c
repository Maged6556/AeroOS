#include "arch/boot_caps.h"
#include "arch/boot_modules.h"
#include "arch/interrupts.h"
#include "arch/serial.h"
#include "abi/polyglot_abi.h"
#include "core/aero_conf.h"
#include "core/panic.h"
#include "dev/pci.h"
#include "fs/vfs.h"
#include "mm/pmm.h"
#include "mm/vmm.h"

static void serial_write_u32(uint32_t value)
{
    char digits[10];
    uint32_t count = 0;

    do {
        digits[count++] = (char)('0' + value % 10u);
        value /= 10u;
    } while (value != 0 && count < sizeof(digits));

    while (count != 0) {
        char text[2] = {digits[--count], '\0'};
        serial_com1_write(text);
    }
}

static void serial_write_status(const char *name, uint8_t available,
                                uint8_t known)
{
    serial_com1_write(name);
    if (known == 0)
        serial_com1_write("=unknown\r\n");
    else if (available != 0)
        serial_com1_write("=yes\r\n");
    else
        serial_com1_write("=no (fallback)\r\n");
}

void kernel_main(void)
{
    boot_caps_t caps;
    static const uint8_t utf8_probe[] = {0x41u, 0xc2u, 0xa2u};
    uint32_t rust_abi;
    int32_t utf8_status;
    uint32_t cpp_flags;
    uint64_t boot_tsc;
    uintptr_t pmm_test_page;
    pci_device_t pci_devices[128];
    size_t pci_device_count;
    size_t pci_vmware_count;
    int pmm_ready;
    int vmm_ready;
    aero_config_t config;
    vfs_file_t config_file;
    const void *initrd_address;
    uint64_t initrd_size;
    int config_loaded;
    int serial_ready;

    serial_ready = serial_com1_init();
    if (serial_ready)
        serial_com1_write("AeroOS: early COM1 boot log\r\n");
    arch_interrupts_init();
    pmm_ready = pmm_init();
    if (pmm_ready && serial_ready) {
        volatile uint64_t *test_mapping;
        uint64_t saved_value;
        int mapping_ok;

        serial_com1_write("AeroOS: PMM free pages=");
        serial_write_u32((uint32_t)pmm_free_pages());
        serial_com1_write("\r\n");
        pmm_test_page = pmm_alloc_page();
        test_mapping = (volatile uint64_t *)pmm_phys_to_virt(pmm_test_page);
        mapping_ok = 0;
        if (pmm_test_page != 0 && test_mapping != 0) {
            saved_value = *test_mapping;
            *test_mapping = 0xa3e05afe12345678ull;
            mapping_ok = *test_mapping == 0xa3e05afe12345678ull;
            *test_mapping = saved_value;
        }
        if (mapping_ok && pmm_free_page(pmm_test_page))
            serial_com1_write("AeroOS: PMM allocate/free check passed\r\n");
        else
            serial_com1_write("AeroOS: PMM allocate/free check failed\r\n");
    } else if (serial_ready) {
        serial_com1_write("AeroOS: PMM unavailable\r\n");
    }
    vmm_ready = pmm_ready && vmm_init();
    if (vmm_ready) {
        uintptr_t test_page = pmm_alloc_page();
        uintptr_t test_address = vmm_test_address();
        volatile uint64_t *mapped = (volatile uint64_t *)test_address;
        int map_ok = test_page != 0 &&
                     vmm_map_page(test_address, test_page, VMM_PAGE_WRITABLE);
        if (map_ok) {
            *mapped = 0x564d4d5f54455354ull;
            map_ok = *mapped == 0x564d4d5f54455354ull;
            map_ok = vmm_unmap_page(test_address) && map_ok;
        }
        if (test_page != 0)
            (void)pmm_free_page(test_page);
        if (serial_ready)
            serial_com1_write(map_ok ? "AeroOS: VMM map/unmap check passed\r\n"
                                     : "AeroOS: VMM map/unmap check failed\r\n");
    } else if (serial_ready) {
        serial_com1_write("AeroOS: VMM unavailable\r\n");
    }
    aero_config_defaults(&config);
    config_loaded = 0;
    if (boot_module_find("aero-initrd", &initrd_address, &initrd_size) &&
        initrd_size <= (uint64_t)SIZE_MAX &&
        vfs_mount_ustar(initrd_address, (size_t)initrd_size) &&
        vfs_read_file("/etc/aero.conf", &config_file) &&
        config_file.size <= AERO_CONF_MAX_BYTES &&
        aero_conf_parse(config_file.data, config_file.size, &config) == 0)
        config_loaded = 1;
    if (serial_ready) {
        if (config_loaded)
            serial_com1_write("AeroOS: config loaded from read-only initrd\r\n");
        else
            serial_com1_write("AeroOS: config unavailable or invalid; safe defaults active\r\n");
    }
    pci_device_count = pci_scan(pci_devices,
                                sizeof(pci_devices) / sizeof(pci_devices[0]));
    pci_vmware_count = 0;
    for (size_t i = 0; i < pci_device_count &&
                       i < sizeof(pci_devices) / sizeof(pci_devices[0]); ++i) {
        if (pci_devices[i].vendor_id == 0x15adu)
            ++pci_vmware_count;
    }
    if (serial_ready) {
        serial_com1_write("AeroOS: PCI devices discovered=");
        serial_write_u32((uint32_t)pci_device_count);
        serial_com1_write(" (VMware=");
        serial_write_u32((uint32_t)pci_vmware_count);
        serial_com1_write(")\r\n");
    }
#ifdef AERO_EXCEPTION_TEST
    __asm__ volatile("ud2");
#endif
#ifdef AERO_PANIC_TEST
    aero_panic("intentional panic test", 0, 0, 0);
#endif
    boot_caps_detect(&caps);
    rust_abi = aero_rust_abi_version();
    utf8_status = aero_rust_validate_utf8_len(utf8_probe, sizeof(utf8_probe));
    cpp_flags = aero_cpp_policy_flags(0, 0, 0);
    boot_tsc = aero_asm_rdtsc_raw();

    if (serial_ready) {
        serial_com1_write("AeroOS: kernel_main reached\r\n");
        if (caps.firmware_known != 0 && caps.firmware == AERO_FW_BIOS)
            serial_com1_write("AeroOS: firmware=BIOS\r\n");
        else if (caps.firmware_known != 0 && caps.firmware == AERO_FW_UEFI)
            serial_com1_write("AeroOS: firmware=UEFI\r\n");
        serial_write_status("AeroOS: LFB", caps.has_lfb,
                            (caps.known & BOOT_CAP_FRAMEBUFFER) != 0);
        serial_write_status("AeroOS: memory map", (uint8_t)pmm_ready, 1);
        serial_write_status("AeroOS: IOMMU", 0,
                            (caps.known & BOOT_CAP_IOMMU) != 0);
        serial_com1_write("AeroOS: default_drop=");
        serial_write_u32(config.default_drop);
        serial_com1_write("\r\n");
        if (caps.has_lfb == 0)
            serial_com1_write("AeroOS: framebuffer fallback=serial console\r\n");
        if (rust_abi != AERO_RUST_ABI_VERSION || utf8_status != 0 || cpp_flags != 0)
            serial_com1_write("AeroOS: polyglot ABI check failed\r\n");
        else
            serial_com1_write("AeroOS: polyglot C ABI ready\r\n");
    }

    (void)boot_tsc;
    boot_framebuffer_run_ui();

    for (;;) {
        __asm__ volatile("cli; hlt");
    }
}
