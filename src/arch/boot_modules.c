#include "arch/boot_modules.h"

struct limine_file {
    uint64_t revision;
    void *address;
    uint64_t size;
    char *path;
    char *string;
};

struct limine_module_response {
    uint64_t revision;
    uint64_t module_count;
    struct limine_file **modules;
};

struct limine_module_request {
    uint64_t id[4];
    uint64_t revision;
    struct limine_module_response *response;
};

static volatile struct limine_module_request module_request
    __attribute__((used, section(".limine_requests"), aligned(8))) = {
        {0xc7b1dd30df4c8b88ull, 0x0a82e883a194f07bull,
         0x3e7e279702be32afull, 0xca1c4f3bd1280ceeull},
        0,
        0
    };

static int string_equal(const char *left, const char *right)
{
    if (left == 0 || right == 0)
        return 0;
    while (*left != '\0' && *left == *right) {
        ++left;
        ++right;
    }
    return *left == *right;
}

int boot_module_find(const char *name, const void **address, uint64_t *size)
{
    struct limine_module_response *response = module_request.response;

    if (name == 0 || address == 0 || size == 0 || response == 0 ||
        response->modules == 0)
        return 0;
    for (uint64_t i = 0; i < response->module_count; ++i) {
        struct limine_file *file = response->modules[i];
        if (file != 0 && file->address != 0 &&
            string_equal(file->string, name)) {
            *address = file->address;
            *size = file->size;
            return 1;
        }
    }
    return 0;
}
