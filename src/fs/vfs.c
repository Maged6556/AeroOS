#include "fs/vfs.h"

#define USTAR_BLOCK_SIZE 512u
#define USTAR_NAME_OFFSET 0u
#define USTAR_NAME_SIZE 100u
#define USTAR_SIZE_OFFSET 124u
#define USTAR_SIZE_SIZE 12u
#define USTAR_CHECKSUM_OFFSET 148u
#define USTAR_CHECKSUM_SIZE 8u
#define USTAR_TYPE_OFFSET 156u
#define USTAR_MAGIC_OFFSET 257u

typedef struct {
    char path[VFS_MAX_PATH];
    const uint8_t *data;
    size_t size;
} vfs_entry_t;

static vfs_entry_t entries[VFS_MAX_FILES];
static size_t entry_count;

static int bytes_equal(const uint8_t *left, const char *right, size_t length)
{
    for (size_t i = 0; i < length; ++i) {
        if (left[i] != (uint8_t)right[i])
            return 0;
    }
    return 1;
}

static int strings_equal(const char *left, const char *right)
{
    while (*left != '\0' && *left == *right) {
        ++left;
        ++right;
    }
    return *left == *right;
}

static int block_is_zero(const uint8_t *block)
{
    for (size_t i = 0; i < USTAR_BLOCK_SIZE; ++i) {
        if (block[i] != 0)
            return 0;
    }
    return 1;
}

static int parse_octal(const uint8_t *field, size_t length, uint64_t *value)
{
    uint64_t result = 0;
    size_t i = 0;
    int saw_digit = 0;

    while (i < length && (field[i] == ' ' || field[i] == '\0'))
        ++i;
    for (; i < length && field[i] != '\0' && field[i] != ' '; ++i) {
        if (field[i] < '0' || field[i] > '7')
            return 0;
        if (result > (UINT64_MAX - (uint64_t)(field[i] - '0')) / 8u)
            return 0;
        result = result * 8u + (uint64_t)(field[i] - '0');
        saw_digit = 1;
    }
    if (!saw_digit) {
        *value = 0;
        return 1;
    }
    *value = result;
    return 1;
}

static size_t field_length(const uint8_t *field, size_t maximum)
{
    size_t length = 0;
    while (length < maximum && field[length] != 0)
        ++length;
    return length;
}

static int make_path(char *output, const uint8_t *header)
{
    size_t name_length = field_length(header + USTAR_NAME_OFFSET,
                                      USTAR_NAME_SIZE);
    size_t prefix_length = field_length(header + 345u, 155u);
    size_t out = 0;
    size_t i = 0;

    while (i < name_length && header[i] == '.')
        ++i;
    if (i < name_length && header[i] == '/')
        ++i;
    if (prefix_length != 0) {
        if (prefix_length >= VFS_MAX_PATH)
            return 0;
        for (size_t j = 0; j < prefix_length; ++j)
            output[out++] = (char)header[345u + j];
        if (out == 0 || output[out - 1u] != '/')
            output[out++] = '/';
    }
    while (i < name_length) {
        if (out + 1u >= VFS_MAX_PATH)
            return 0;
        output[out++] = (char)header[i++];
    }
    if (out == 0)
        return 0;
    output[out] = '\0';
    return 1;
}

static int checksum_valid(const uint8_t *header)
{
    uint64_t expected;
    uint64_t actual = 0;

    if (!parse_octal(header + USTAR_CHECKSUM_OFFSET,
                     USTAR_CHECKSUM_SIZE, &expected))
        return 0;
    for (size_t i = 0; i < USTAR_BLOCK_SIZE; ++i) {
        if (i >= USTAR_CHECKSUM_OFFSET &&
            i < USTAR_CHECKSUM_OFFSET + USTAR_CHECKSUM_SIZE)
            actual += ' ';
        else
            actual += header[i];
    }
    return actual == expected;
}

static int path_equal(const char *left, const char *right)
{
    while (*left == '/') ++left;
    while (*right == '/') ++right;
    return strings_equal(left, right);
}

int vfs_mount_ustar(const void *archive, size_t size)
{
    const uint8_t *bytes = (const uint8_t *)archive;
    size_t offset = 0;
    size_t count = 0;

    entry_count = 0;
    if (archive == 0 || size < USTAR_BLOCK_SIZE)
        return 0;
    while (offset <= size - USTAR_BLOCK_SIZE) {
        const uint8_t *header = bytes + offset;
        uint64_t file_size;
        uint64_t data_offset;
        uint64_t padded_size;
        uint8_t type;

        if (block_is_zero(header))
            break;
        if (!bytes_equal(header + USTAR_MAGIC_OFFSET, "ustar", 5u) ||
            !checksum_valid(header) ||
            !parse_octal(header + USTAR_SIZE_OFFSET, USTAR_SIZE_SIZE,
                         &file_size))
            return 0;
        data_offset = (uint64_t)offset + USTAR_BLOCK_SIZE;
        if (file_size > UINT64_MAX - (USTAR_BLOCK_SIZE - 1u))
            return 0;
        padded_size = (file_size + USTAR_BLOCK_SIZE - 1u) &
                      ~(uint64_t)(USTAR_BLOCK_SIZE - 1u);
        if (data_offset > size || padded_size > size - data_offset)
            return 0;

        type = header[USTAR_TYPE_OFFSET];
        if (type == 0 || type == '0') {
            if (count >= VFS_MAX_FILES)
                return 0;
            if (!make_path(entries[count].path, header))
                return 0;
            for (size_t i = 0; i < count; ++i) {
                if (strings_equal(entries[i].path, entries[count].path))
                    return 0;
            }
            entries[count].data = bytes + (size_t)data_offset;
            entries[count].size = (size_t)file_size;
            ++count;
        } else if (type != '5') {
            return 0;
        }
        if (padded_size > SIZE_MAX - (size_t)data_offset)
            return 0;
        offset = (size_t)(data_offset + padded_size);
    }

    if (count == 0)
        return 0;
    entry_count = count;
    return 1;
}

int vfs_read_file(const char *path, vfs_file_t *file)
{
    if (path == 0 || file == 0)
        return 0;
    for (size_t i = 0; i < entry_count; ++i) {
        if (path_equal(entries[i].path, path)) {
            file->data = (const char *)entries[i].data;
            file->size = entries[i].size;
            return 1;
        }
    }
    return 0;
}

size_t vfs_file_count(void)
{
    return entry_count;
}
