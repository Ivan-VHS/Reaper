#define _GNU_SOURCE 1

#include "reaper/hardware_uio.h"

#if defined(__linux__)

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <sys/types.h>
#include <unistd.h>

#define REAPER_HW_UIO_SYSFS_ROOT "/sys/class/uio"
#define REAPER_HW_UIO_MAX_MAP_BYTES (UINT64_C(64) * UINT64_C(1024) * UINT64_C(1024))
#define REAPER_HW_UIO_MAX_ATTRIBUTE 96U

#if defined(__x86_64__) || defined(__aarch64__) || \
    (defined(__arm__) && defined(__ARM_ARCH) && __ARM_ARCH >= 7) || \
    defined(__riscv)
#define REAPER_HW_UIO_HAS_IO_BARRIER 1
#else
#define REAPER_HW_UIO_HAS_IO_BARRIER 0
#endif

struct ReaperHwUio {
    int fd;
    void *mapping;
    size_t mapping_length;
    volatile uint8_t *register_base;
    uint64_t physical_base;
    uint64_t region_size;
    uint32_t granted_capabilities;
};

static ReaperHwStatus uio_fail(
    ReaperHwError *error,
    ReaperHwStatus status,
    uint64_t address,
    const char *message
) {
    if (error != NULL) {
        error->status = status;
        error->address = address;
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return status;
}

static ReaperHwStatus uio_fail_errno(
    ReaperHwError *error,
    ReaperHwStatus status,
    uint64_t address,
    const char *operation
) {
    char message[160];
    (void)snprintf(message, sizeof message, "%s: %s", operation, strerror(errno));
    return uio_fail(error, status, address, message);
}

static void uio_clear_error(ReaperHwError *error) {
    if (error != NULL) {
        error->status = REAPER_HW_OK;
        error->address = 0;
        error->message[0] = '\0';
    }
}

static bool valid_capabilities(uint32_t capabilities) {
    const uint32_t allowed = REAPER_HW_CAP_MMIO_READ | REAPER_HW_CAP_MMIO_WRITE;
    return capabilities != 0U && (capabilities & ~allowed) == 0U;
}

static bool parse_uio_device(const char *path, unsigned *device_index) {
    static const char prefix[] = "/dev/uio";
    const char *cursor;
    unsigned value = 0U;

    if (path == NULL || device_index == NULL ||
        strncmp(path, prefix, sizeof prefix - 1U) != 0)
        return false;

    cursor = path + sizeof prefix - 1U;
    if (*cursor == '\0') return false;
    for (; *cursor != '\0'; ++cursor) {
        unsigned digit;
        if (*cursor < '0' || *cursor > '9') return false;
        digit = (unsigned)(*cursor - '0');
        if (value > (UINT_MAX - digit) / 10U) return false;
        value = value * 10U + digit;
    }
    *device_index = value;
    return true;
}

static bool read_sysfs_device_number(
    unsigned device_index,
    unsigned *device_major,
    unsigned *device_minor
) {
    char path[160];
    char buffer[64];
    char *cursor;
    char *end = NULL;
    unsigned long parsed_major;
    unsigned long parsed_minor;
    ssize_t length;
    int fd;
    size_t index;

    if (device_major == NULL || device_minor == NULL) return false;
    if (snprintf(path, sizeof path, "%s/uio%u/dev",
                 REAPER_HW_UIO_SYSFS_ROOT, device_index) >= (int)sizeof path)
        return false;
    fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return false;
    length = read(fd, buffer, sizeof buffer - 1U);
    (void)close(fd);
    if (length <= 0) return false;
    buffer[(size_t)length] = '\0';

    errno = 0;
    parsed_major = strtoul(buffer, &end, 10);
    if (errno != 0 || end == buffer || *end != ':') return false;
    cursor = end + 1;
    errno = 0;
    parsed_minor = strtoul(cursor, &end, 10);
    if (errno != 0 || end == cursor ||
        parsed_major > UINT_MAX || parsed_minor > UINT_MAX)
        return false;
    for (index = (size_t)(end - buffer); index < (size_t)length; ++index) {
        if (buffer[index] != ' ' && buffer[index] != '\t' &&
            buffer[index] != '\r' && buffer[index] != '\n')
            return false;
    }
    *device_major = (unsigned)parsed_major;
    *device_minor = (unsigned)parsed_minor;
    return true;
}

static bool read_sysfs_u64(
    unsigned device_index,
    uint32_t map_index,
    const char *attribute,
    uint64_t *value
) {
    char path[256];
    char buffer[REAPER_HW_UIO_MAX_ATTRIBUTE];
    char *end = NULL;
    unsigned long long parsed;
    ssize_t length;
    int fd;
    size_t index;

    if (value == NULL) return false;
    if (snprintf(path, sizeof path, "%s/uio%u/maps/map%u/%s",
                 REAPER_HW_UIO_SYSFS_ROOT, device_index, map_index, attribute)
        >= (int)sizeof path)
        return false;

    fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return false;
    length = read(fd, buffer, sizeof buffer - 1U);
    {
        const int saved_errno = errno;
        (void)close(fd);
        errno = saved_errno;
    }
    if (length <= 0) return false;
    buffer[(size_t)length] = '\0';

    errno = 0;
    parsed = strtoull(buffer, &end, 0);
    if (errno != 0 || end == buffer) return false;
    for (index = (size_t)(end - buffer); index < (size_t)length; ++index) {
        if (buffer[index] != ' ' && buffer[index] != '\t' &&
            buffer[index] != '\r' && buffer[index] != '\n')
            return false;
    }
    *value = (uint64_t)parsed;
    return true;
}

static uint64_t byte_swap(uint64_t value, uint8_t width_bits) {
    switch (width_bits) {
    case 8:
        return value & UINT64_C(0xff);
    case 16:
        return (uint64_t)__builtin_bswap16((uint16_t)value);
    case 32:
        return (uint64_t)__builtin_bswap32((uint32_t)value);
    case 64:
        return __builtin_bswap64(value);
    default:
        return value;
    }
}

static bool host_is_little_endian(void) {
    const uint16_t marker = UINT16_C(1);
    return *((const uint8_t *)&marker) == UINT8_C(1);
}

static uint64_t convert_endian(
    uint64_t value,
    uint8_t width_bits,
    ReaperHwEndian endian
) {
    bool device_little;
    if (endian == REAPER_HW_ENDIAN_NATIVE) return value;
    device_little = endian == REAPER_HW_ENDIAN_LITTLE;
    return device_little == host_is_little_endian()
        ? value : byte_swap(value, width_bits);
}

static bool valid_uio_read_order(ReaperHwMemoryOrder order) {
    if (order == REAPER_HW_ORDER_RELAXED) return true;
#if REAPER_HW_UIO_HAS_IO_BARRIER
    return order == REAPER_HW_ORDER_ACQUIRE ||
           order == REAPER_HW_ORDER_SEQ_CST;
#else
    return false;
#endif
}

static bool valid_uio_write_order(ReaperHwMemoryOrder order) {
    if (order == REAPER_HW_ORDER_RELAXED) return true;
#if REAPER_HW_UIO_HAS_IO_BARRIER
    return order == REAPER_HW_ORDER_RELEASE ||
           order == REAPER_HW_ORDER_SEQ_CST;
#else
    return false;
#endif
}

static bool valid_uio_endian(ReaperHwEndian endian) {
    return endian == REAPER_HW_ENDIAN_NATIVE ||
           endian == REAPER_HW_ENDIAN_LITTLE ||
           endian == REAPER_HW_ENDIAN_BIG;
}

static bool address_to_offset(
    const ReaperHwUio *uio,
    uint64_t address,
    uint8_t width_bits,
    size_t *offset
) {
    uint64_t width_bytes;
    uint64_t relative;

    if (uio == NULL || offset == NULL) return false;
    switch (width_bits) {
    case 8: width_bytes = 1U; break;
    case 16: width_bytes = 2U; break;
    case 32: width_bytes = 4U; break;
    case 64: width_bytes = 8U; break;
    default: return false;
    }
    if (address < uio->physical_base) return false;
    relative = address - uio->physical_base;
    if (relative > uio->region_size ||
        width_bytes > uio->region_size - relative ||
        relative > (uint64_t)SIZE_MAX)
        return false;
    if ((address % width_bytes) != 0U) return false;
    *offset = (size_t)relative;
    return true;
}

static void device_io_barrier(void) {
#if defined(__aarch64__)
    __asm__ volatile("dmb osh" ::: "memory");
#elif defined(__arm__) && defined(__ARM_ARCH) && __ARM_ARCH >= 7
    __asm__ volatile("dmb" ::: "memory");
#elif defined(__riscv)
    __asm__ volatile("fence iorw, iorw" ::: "memory");
#elif defined(__x86_64__)
    __asm__ volatile("mfence" ::: "memory");
#else
    atomic_thread_fence(memory_order_seq_cst);
#endif
}

static void device_read_barrier_before(ReaperHwMemoryOrder order) {
    if (order == REAPER_HW_ORDER_SEQ_CST) device_io_barrier();
}

static void device_read_barrier_after(ReaperHwMemoryOrder order) {
    if (order == REAPER_HW_ORDER_ACQUIRE || order == REAPER_HW_ORDER_SEQ_CST)
        device_io_barrier();
}

static void device_write_barrier_before(ReaperHwMemoryOrder order) {
    if (order == REAPER_HW_ORDER_RELEASE || order == REAPER_HW_ORDER_SEQ_CST)
        device_io_barrier();
}

static void device_write_barrier_after(ReaperHwMemoryOrder order) {
    if (order == REAPER_HW_ORDER_SEQ_CST) device_io_barrier();
}

static int uio_bus_read(
    void *context,
    ReaperHwSpace space,
    uint64_t address,
    uint8_t width_bits,
    ReaperHwEndian endian,
    ReaperHwMemoryOrder order,
    uint64_t *value
) {
    ReaperHwUio *uio = (ReaperHwUio *)context;
    size_t offset;
    volatile uint8_t *p;
    uint64_t raw;

    if (uio == NULL || value == NULL || space != REAPER_HW_SPACE_MMIO ||
        (uio->granted_capabilities & REAPER_HW_CAP_MMIO_READ) == 0U ||
        !valid_uio_read_order(order) || !valid_uio_endian(endian) ||
        !address_to_offset(uio, address, width_bits, &offset))
        return 0;

    if (width_bits == 64 && sizeof(uintptr_t) < 8U) return 0;
    device_read_barrier_before(order);
    p = uio->register_base + offset;
    switch (width_bits) {
    case 8: raw = *(volatile uint8_t *)p; break;
    case 16: raw = *(volatile uint16_t *)p; break;
    case 32: raw = *(volatile uint32_t *)p; break;
    case 64: raw = *(volatile uint64_t *)p; break;
    default: return 0;
    }
    device_read_barrier_after(order);
    *value = convert_endian(raw, width_bits, endian);
    return 1;
}

static int uio_bus_write(
    void *context,
    ReaperHwSpace space,
    uint64_t address,
    uint8_t width_bits,
    ReaperHwEndian endian,
    ReaperHwMemoryOrder order,
    uint64_t value
) {
    ReaperHwUio *uio = (ReaperHwUio *)context;
    size_t offset;
    volatile uint8_t *p;
    uint64_t raw;

    if (uio == NULL || space != REAPER_HW_SPACE_MMIO ||
        (uio->granted_capabilities & REAPER_HW_CAP_MMIO_WRITE) == 0U ||
        !valid_uio_write_order(order) || !valid_uio_endian(endian) ||
        !address_to_offset(uio, address, width_bits, &offset))
        return 0;

    if (width_bits == 64U && sizeof(uintptr_t) < 8U) return 0;
    p = uio->register_base + offset;
    raw = convert_endian(value, width_bits, endian);
    device_write_barrier_before(order);
    switch (width_bits) {
    case 8: *(volatile uint8_t *)p = (uint8_t)raw; break;
    case 16: *(volatile uint16_t *)p = (uint16_t)raw; break;
    case 32: *(volatile uint32_t *)p = (uint32_t)raw; break;
    case 64: *(volatile uint64_t *)p = raw; break;
    default: return 0;
    }
    device_write_barrier_after(order);
    return 1;
}

static ReaperHwStatus create_mapping(
    int fd,
    uint64_t physical_base,
    uint64_t region_size,
    size_t mapping_length,
    size_t page_offset,
    uint32_t capabilities,
    off_t file_offset,
    ReaperHwUio **out_uio,
    ReaperHwError *error
) {
    ReaperHwUio *uio;
    void *mapping;
    int map_protection = PROT_READ;

    if (out_uio == NULL || *out_uio != NULL || fd < 0 ||
        region_size == 0U || !valid_capabilities(capabilities) ||
        mapping_length == 0U || page_offset >= mapping_length ||
        region_size > (uint64_t)(mapping_length - page_offset))
        return uio_fail(error, REAPER_HW_INVALID_ARGUMENT, physical_base,
                        "invalid UIO mapping arguments");

    if ((capabilities & REAPER_HW_CAP_MMIO_WRITE) != 0U)
        map_protection |= PROT_WRITE;

    mapping = mmap(NULL, mapping_length, map_protection, MAP_SHARED, fd, file_offset);
    if (mapping == MAP_FAILED)
        return uio_fail_errno(error, REAPER_HW_BUS_FAILURE, physical_base,
                              "mmap UIO region");

    uio = (ReaperHwUio *)calloc(1U, sizeof *uio);
    if (uio == NULL) {
        (void)munmap(mapping, mapping_length);
        return uio_fail(error, REAPER_HW_BUS_FAILURE, physical_base,
                        "allocate UIO adapter state");
    }

    uio->fd = fd;
    uio->mapping = mapping;
    uio->mapping_length = mapping_length;
    uio->register_base = (volatile uint8_t *)mapping + page_offset;
    uio->physical_base = physical_base;
    uio->region_size = region_size;
    uio->granted_capabilities = capabilities;
    *out_uio = uio;
    uio_clear_error(error);
    return REAPER_HW_OK;
}

ReaperHwStatus reaper_hw_uio_open(
    const ReaperHwUioConfig *config,
    ReaperHwUio **out_uio,
    ReaperHwError *error
) {
    unsigned device_index;
    uint64_t sysfs_base = 0U;
    uint64_t sysfs_size = 0U;
    uint64_t page_offset = 0U;
    uint64_t map_length;
    uint64_t file_offset;
    long page_size;
    int fd;
    struct stat metadata;
    ReaperHwStatus status;

    uio_clear_error(error);
    if (out_uio == NULL)
        return uio_fail(error, REAPER_HW_INVALID_ARGUMENT, 0U,
                        "UIO output handle is required");
    if (*out_uio != NULL)
        return uio_fail(error, REAPER_HW_INVALID_ARGUMENT, 0U,
                        "UIO output handle must be NULL");
    if (config == NULL || !parse_uio_device(config->device_path, &device_index) ||
        config->expected_size == 0U ||
        config->expected_size > REAPER_HW_UIO_MAX_MAP_BYTES ||
        config->expected_size > UINT64_MAX - config->expected_base ||
        !valid_capabilities(config->granted_capabilities))
        return uio_fail(error, REAPER_HW_INVALID_ARGUMENT, 0U,
                        "expected /dev/uioN, bounded range and explicit capabilities");

    fd = open(config->device_path,
              ((config->granted_capabilities & REAPER_HW_CAP_MMIO_WRITE) != 0U
                  ? O_RDWR : O_RDONLY) | O_CLOEXEC | O_NOFOLLOW);
    if (fd < 0)
        return uio_fail_errno(error, REAPER_HW_ACCESS_DENIED, config->expected_base,
                              "open UIO device");
    if (fstat(fd, &metadata) != 0 || !S_ISCHR(metadata.st_mode)) {
        (void)close(fd);
        return uio_fail(error, REAPER_HW_ACCESS_DENIED, config->expected_base,
                        "UIO path is not a character device");
    }
    {
        unsigned sysfs_major = 0U;
        unsigned sysfs_minor = 0U;
        if (!read_sysfs_device_number(device_index, &sysfs_major, &sysfs_minor) ||
            sysfs_major != major(metadata.st_rdev) ||
            sysfs_minor != minor(metadata.st_rdev)) {
            (void)close(fd);
            return uio_fail(error, REAPER_HW_ACCESS_DENIED, config->expected_base,
                            "opened UIO character device does not match sysfs identity");
        }
    }
    if (!read_sysfs_u64(device_index, config->map_index, "addr", &sysfs_base) ||
        !read_sysfs_u64(device_index, config->map_index, "size", &sysfs_size) ||
        !read_sysfs_u64(device_index, config->map_index, "offset", &page_offset)) {
        (void)close(fd);
        return uio_fail(error, REAPER_HW_BUS_FAILURE, config->expected_base,
                        "cannot read UIO map identity from sysfs");
    }

    page_size = sysconf(_SC_PAGESIZE);
    if (page_size <= 0 || page_offset >= (uint64_t)page_size) {
        (void)close(fd);
        return uio_fail(error, REAPER_HW_INVALID_REGION, config->expected_base,
                        "UIO map offset is not a valid page offset");
    }
    if (sysfs_base % (uint64_t)page_size != 0U ||
        sysfs_size == 0U || sysfs_size % (uint64_t)page_size != 0U ||
        page_offset >= (uint64_t)page_size ||
        sysfs_base > UINT64_MAX - page_offset ||
        sysfs_base + page_offset != config->expected_base ||
        page_offset >= sysfs_size ||
        config->expected_size > sysfs_size - page_offset) {
        (void)close(fd);
        return uio_fail(error, REAPER_HW_ACCESS_DENIED, config->expected_base,
                        "UIO map is not a page-aligned physical map or its granted range does not match sysfs");
    }

    /* Map only the pages intersecting the explicitly granted resource.
       UIO reports a page-aligned map base; offset identifies the real
       resource start within the first page. */
    if (config->expected_size > UINT64_MAX - page_offset ||
        page_offset + config->expected_size >
            UINT64_MAX - ((uint64_t)page_size - 1U)) {
        (void)close(fd);
        return uio_fail(error, REAPER_HW_INVALID_REGION, config->expected_base,
                        "granted UIO range overflows the mmap length");
    }
    map_length = ((page_offset + config->expected_size +
                   (uint64_t)page_size - 1U) /
                  (uint64_t)page_size) * (uint64_t)page_size;
    if (map_length > sysfs_size ||
        map_length > REAPER_HW_UIO_MAX_MAP_BYTES ||
        map_length > (uint64_t)SIZE_MAX) {
        (void)close(fd);
        return uio_fail(error, REAPER_HW_INVALID_REGION, config->expected_base,
                        "granted UIO pages exceed the bounded sysfs map");
    }
    if ((uint64_t)config->map_index >
        (uint64_t)INT64_MAX / (uint64_t)page_size) {
        (void)close(fd);
        return uio_fail(error, REAPER_HW_INVALID_ARGUMENT, config->expected_base,
                        "UIO map index overflows the mmap file offset");
    }
    file_offset = (uint64_t)config->map_index * (uint64_t)page_size;
    {
        const off_t mmap_offset = (off_t)file_offset;
        if (mmap_offset < 0 || (uint64_t)mmap_offset != file_offset) {
            (void)close(fd);
            return uio_fail(error, REAPER_HW_INVALID_ARGUMENT, config->expected_base,
                            "UIO map index does not fit the host mmap offset type");
        }

        status = create_mapping(fd, config->expected_base, config->expected_size,
                                (size_t)map_length, (size_t)page_offset,
                                config->granted_capabilities, mmap_offset,
                                out_uio, error);
    }
    if (status != REAPER_HW_OK) {
        (void)close(fd);
        return status;
    }
    return REAPER_HW_OK;
}

ReaperHwStatus reaper_hw_uio_get_region(
    const ReaperHwUio *uio,
    ReaperHwRegion *region,
    ReaperHwError *error
) {
    uio_clear_error(error);
    if (uio == NULL || region == NULL)
        return uio_fail(error, REAPER_HW_INVALID_ARGUMENT, 0U,
                        "UIO handle and region output are required");
    region->base = uio->physical_base;
    region->size = uio->region_size;
    region->space = REAPER_HW_SPACE_MMIO;
    return REAPER_HW_OK;
}

ReaperHwStatus reaper_hw_uio_get_bus(
    ReaperHwUio *uio,
    ReaperHwBus *bus,
    ReaperHwError *error
) {
    uio_clear_error(error);
    if (uio == NULL || bus == NULL)
        return uio_fail(error, REAPER_HW_INVALID_ARGUMENT, 0U,
                        "UIO handle and bus output are required");
    bus->context = uio;
    bus->read = uio_bus_read;
    bus->write = uio_bus_write;
    return REAPER_HW_OK;
}

void reaper_hw_uio_close(ReaperHwUio *uio) {
    if (uio == NULL) return;
    if (uio->mapping != NULL && uio->mapping != MAP_FAILED)
        (void)munmap(uio->mapping, uio->mapping_length);
    if (uio->fd >= 0) (void)close(uio->fd);
    memset(uio, 0, sizeof *uio);
    free(uio);
}

#ifdef REAPER_HW_UIO_TESTING
ReaperHwStatus reaper_hw_uio_test_bind(
    int backing_fd,
    uint64_t physical_base,
    size_t region_size,
    size_t page_offset,
    uint32_t granted_capabilities,
    ReaperHwUio **out_uio,
    ReaperHwError *error
) {
    long page_size = sysconf(_SC_PAGESIZE);
    int fd;
    size_t mapping_length;

    uio_clear_error(error);
    if (page_size <= 0 || page_offset >= (size_t)page_size ||
        region_size == 0U || region_size > REAPER_HW_UIO_MAX_MAP_BYTES ||
        region_size > SIZE_MAX - page_offset)
        return uio_fail(error, REAPER_HW_INVALID_ARGUMENT, physical_base,
                        "invalid test mapping range");
    mapping_length = region_size + page_offset;
    fd = fcntl(backing_fd, F_DUPFD_CLOEXEC, 0);
    if (fd < 0)
        return uio_fail_errno(error, REAPER_HW_BUS_FAILURE, physical_base,
                              "duplicate test backing file");
    {
        ReaperHwStatus status = create_mapping(fd, physical_base, region_size,
                                               mapping_length, page_offset,
                                               granted_capabilities, 0, out_uio, error);
        if (status != REAPER_HW_OK) (void)close(fd);
        return status;
    }
}
#endif

#endif /* __linux__ */
