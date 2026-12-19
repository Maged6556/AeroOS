#include "mm/pmm.h"

#define PAGE_SHIFT 12u
#define PAGE_SIZE (1ull << PAGE_SHIFT)
#define PMM_MAX_PHYS_BYTES (16ull * 1024ull * 1024ull * 1024ull)
#define PMM_MAX_PAGES (PMM_MAX_PHYS_BYTES / PAGE_SIZE)
#define PMM_BITMAP_BYTES (PMM_MAX_PAGES / 8ull)
#define LIMINE_MEMMAP_USABLE 0u

struct limine_memmap_entry {
    uint64_t base;
    uint64_t length;
    uint64_t type;
};

struct limine_memmap_response {
    uint64_t revision;
    uint64_t entry_count;
    struct limine_memmap_entry **entries;
};

struct limine_memmap_request {
    uint64_t id[4];
    uint64_t revision;
    struct limine_memmap_response *response;
};

struct limine_hhdm_response {
    uint64_t revision;
    uint64_t offset;
};

struct limine_hhdm_request {
    uint64_t id[4];
    uint64_t revision;
    struct limine_hhdm_response *response;
};

static volatile struct limine_memmap_request memmap_request
    __attribute__((used, section(".limine_requests"), aligned(8))) = {
        {0xc7b1dd30df4c8b88ull, 0x0a82e883a194f07bull,
         0x67cf3d9d378a806full, 0xe304acdfc50c3c62ull},
        0,
        0
    };

static volatile struct limine_hhdm_request hhdm_request
    __attribute__((used, section(".limine_requests"), aligned(8))) = {
        {0xc7b1dd30df4c8b88ull, 0x0a82e883a194f07bull,
         0x48dcf1cb8ad2b852ull, 0x63984e959a98244bull},
        0,
        0
    };

static uint8_t managed_bitmap[PMM_BITMAP_BYTES];
static uint8_t allocated_bitmap[PMM_BITMAP_BYTES];
static uint64_t free_page_count;
static uint64_t allocation_cursor;
static uint64_t hhdm_offset;
static int initialized;

static int bit_is_set(const uint8_t *bitmap, uint64_t page)
{
    return (bitmap[page >> 3] & (uint8_t)(1u << (page & 7u))) != 0;
}

static void bit_set(uint8_t *bitmap, uint64_t page)
{
    bitmap[page >> 3] |= (uint8_t)(1u << (page & 7u));
}

static void bit_clear(uint8_t *bitmap, uint64_t page)
{
    bitmap[page >> 3] &= (uint8_t)~(1u << (page & 7u));
}

static void add_usable_range(uint64_t base, uint64_t length)
{
    uint64_t end;
    uint64_t first_page;
    uint64_t end_page;

    if (length == 0 || base > UINT64_MAX - length)
        return;
    end = base + length;
    if (base > UINT64_MAX - (PAGE_SIZE - 1u))
        return;
    first_page = (base + PAGE_SIZE - 1u) >> PAGE_SHIFT;
    end_page = end >> PAGE_SHIFT;
    if (first_page < 256u)
        first_page = 256u;
    if (end_page > PMM_MAX_PAGES)
        end_page = PMM_MAX_PAGES;
    if (first_page >= end_page)
        return;

    for (uint64_t page = first_page; page < end_page; ++page) {
        if (!bit_is_set(managed_bitmap, page)) {
            bit_set(managed_bitmap, page);
            bit_clear(allocated_bitmap, page);
            ++free_page_count;
        }
    }
}

int pmm_init(void)
{
    struct limine_memmap_response *map = memmap_request.response;
    struct limine_hhdm_response *hhdm = hhdm_request.response;

    initialized = 0;
    free_page_count = 0;
    allocation_cursor = 256u;
    hhdm_offset = 0;
    for (uint64_t i = 0; i < PMM_BITMAP_BYTES; ++i) {
        managed_bitmap[i] = 0;
        allocated_bitmap[i] = 0xffu;
    }
    if (map == 0 || map->entries == 0 || map->entry_count == 0 || hhdm == 0)
        return 0;

    hhdm_offset = hhdm->offset;
    for (uint64_t i = 0; i < map->entry_count; ++i) {
        struct limine_memmap_entry *entry = map->entries[i];
        if (entry != 0 && entry->type == LIMINE_MEMMAP_USABLE)
            add_usable_range(entry->base, entry->length);
    }
    initialized = free_page_count != 0;
    return initialized;
}

uintptr_t pmm_alloc_page(void)
{
    if (!initialized)
        return 0;
    for (uint64_t checked = 0; checked < PMM_MAX_PAGES; ++checked) {
        uint64_t page = allocation_cursor++;
        if (allocation_cursor >= PMM_MAX_PAGES)
            allocation_cursor = 256u;
        if (page >= PMM_MAX_PAGES)
            continue;
        if (bit_is_set(managed_bitmap, page) &&
            !bit_is_set(allocated_bitmap, page)) {
            bit_set(allocated_bitmap, page);
            --free_page_count;
            return (uintptr_t)(page << PAGE_SHIFT);
        }
    }
    return 0;
}

int pmm_free_page(uintptr_t physical_address)
{
    uint64_t page;

    if (!initialized || (physical_address & (PAGE_SIZE - 1u)) != 0)
        return 0;
    page = physical_address >> PAGE_SHIFT;
    if (page < 256u || page >= PMM_MAX_PAGES ||
        !bit_is_set(managed_bitmap, page) ||
        !bit_is_set(allocated_bitmap, page))
        return 0;
    bit_clear(allocated_bitmap, page);
    ++free_page_count;
    if (page < allocation_cursor)
        allocation_cursor = page;
    return 1;
}

uint64_t pmm_free_pages(void)
{
    return initialized ? free_page_count : 0;
}

void *pmm_phys_to_virt(uintptr_t physical_address)
{
    if (!initialized || (uint64_t)physical_address >= PMM_MAX_PHYS_BYTES ||
        (uint64_t)physical_address > UINT64_MAX - hhdm_offset)
        return 0;
    return (void *)(uintptr_t)(hhdm_offset + physical_address);
}
