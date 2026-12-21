#define _GNU_SOURCE 1
#define REAPER_HW_UIO_TESTING 1

#include "reaper/hardware.h"
#include "reaper/hardware_uio.h"

#include <assert.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int make_backing_file(void) {
    char path[] = "/tmp/reaper-uio-test-XXXXXX";
    int fd = mkstemp(path);
    assert(fd >= 0);
    assert(unlink(path) == 0);
    assert(ftruncate(fd, 4096) == 0);
    return fd;
}

static void test_physical_register_access_and_endian(void) {
    int fd = make_backing_file();
    ReaperHwUio *uio = NULL;
    ReaperHwError error = {0};
    ReaperHwBus bus = {0};
    ReaperHwRegion region = {0};
    const uint32_t grants = REAPER_HW_CAP_MMIO_READ | REAPER_HW_CAP_MMIO_WRITE;
    ReaperHwRegister reg32 = {
        "DATA", 0x10, 32, REAPER_HW_ACCESS_READ_WRITE,
        REAPER_HW_ENDIAN_LITTLE, 0
    };
    ReaperHwRegister reg16 = {
        "CONTROL", 0x20, 16, REAPER_HW_ACCESS_READ_WRITE,
        REAPER_HW_ENDIAN_BIG, 0
    };
    uint64_t value = 0;

    assert(reaper_hw_uio_test_bind(fd, UINT64_C(0x40000000), 256U, 16U,
                                   grants, &uio, &error) == REAPER_HW_OK);
    assert(reaper_hw_uio_get_region(uio, &region, &error) == REAPER_HW_OK);
    assert(region.base == UINT64_C(0x40000000));
    assert(region.size == 256U);
    assert(region.space == REAPER_HW_SPACE_MMIO);
    assert(reaper_hw_uio_get_bus(uio, &bus, &error) == REAPER_HW_OK);

    assert(reaper_hw_write(&bus, &region, &reg32, grants,
                           REAPER_HW_ORDER_RELEASE, UINT64_C(0x1234ABCD),
                           &error) == REAPER_HW_OK);
    assert(reaper_hw_read(&bus, &region, &reg32, grants,
                          REAPER_HW_ORDER_ACQUIRE, &value, &error) == REAPER_HW_OK);
    assert(value == UINT64_C(0x1234ABCD));
    {
        uint8_t bytes[4] = {0};
        assert(pread(fd, bytes, sizeof bytes, 32) == (ssize_t)sizeof bytes);
        assert(bytes[0] == 0xCDU && bytes[1] == 0xABU &&
               bytes[2] == 0x34U && bytes[3] == 0x12U);
    }

    assert(reaper_hw_write(&bus, &region, &reg16, grants,
                           REAPER_HW_ORDER_SEQ_CST, UINT64_C(0x1122),
                           &error) == REAPER_HW_OK);
    assert(reaper_hw_read(&bus, &region, &reg16, grants,
                          REAPER_HW_ORDER_SEQ_CST, &value, &error) == REAPER_HW_OK);
    assert(value == UINT64_C(0x1122));
    {
        uint8_t bytes[2] = {0};
        assert(pread(fd, bytes, sizeof bytes, 48) == (ssize_t)sizeof bytes);
        assert(bytes[0] == 0x11U && bytes[1] == 0x22U);
    }

    reaper_hw_uio_close(uio);
    assert(close(fd) == 0);
}

static void test_capability_is_enforced_by_transport(void) {
    int fd = make_backing_file();
    ReaperHwUio *uio = NULL;
    ReaperHwError error = {0};
    ReaperHwBus bus = {0};
    ReaperHwRegion region = {0};
    ReaperHwRegister reg = {
        "WRITE_GUARDED", 0, 32, REAPER_HW_ACCESS_READ_WRITE,
        REAPER_HW_ENDIAN_NATIVE, 0
    };
    const uint32_t read_only = REAPER_HW_CAP_MMIO_READ;

    assert(reaper_hw_uio_test_bind(fd, UINT64_C(0x50000000), 128U, 0U,
                                   read_only, &uio, &error) == REAPER_HW_OK);
    assert(reaper_hw_uio_get_region(uio, &region, &error) == REAPER_HW_OK);
    assert(reaper_hw_uio_get_bus(uio, &bus, &error) == REAPER_HW_OK);
    assert(reaper_hw_write(&bus, &region, &reg,
                           REAPER_HW_CAP_MMIO_WRITE, REAPER_HW_ORDER_RELEASE,
                           UINT64_C(0xDEADBEEF), &error) == REAPER_HW_BUS_FAILURE);
    reaper_hw_uio_close(uio);
    assert(close(fd) == 0);
}

static void test_transport_rejects_out_of_map_and_unapproved_device_paths(void) {
    int fd = make_backing_file();
    ReaperHwUio *uio = NULL;
    ReaperHwError error = {0};
    ReaperHwBus bus = {0};
    ReaperHwRegion region = {0};
    ReaperHwUio *opened = NULL;
    ReaperHwUioConfig config = {
        "/tmp/anything", 0U, UINT64_C(0x60000000), 128U,
        REAPER_HW_CAP_MMIO_READ
    };
    uint64_t value = 0;

    assert(reaper_hw_uio_test_bind(fd, UINT64_C(0x60000000), 128U, 0U,
                                   REAPER_HW_CAP_MMIO_READ,
                                   &uio, &error) == REAPER_HW_OK);
    assert(reaper_hw_uio_get_region(uio, &region, &error) == REAPER_HW_OK);
    assert(reaper_hw_uio_get_bus(uio, &bus, &error) == REAPER_HW_OK);
    assert(bus.read(bus.context, REAPER_HW_SPACE_MMIO,
                    UINT64_C(0x60000080), 32, REAPER_HW_ENDIAN_NATIVE,
                    REAPER_HW_ORDER_RELAXED, &value) == 0);
    assert(reaper_hw_uio_open(&config, &opened, &error) == REAPER_HW_INVALID_ARGUMENT);
    assert(opened == NULL);
    reaper_hw_uio_close(uio);
    assert(close(fd) == 0);
}

static void test_read_only_transport_can_read(void) {
    int fd = make_backing_file();
    ReaperHwUio *uio = NULL;
    ReaperHwError error = {0};
    ReaperHwBus bus = {0};
    ReaperHwRegion region = {0};
    ReaperHwRegister reg = {
        "ID", 0, 32, REAPER_HW_ACCESS_READ_ONLY,
        REAPER_HW_ENDIAN_NATIVE, 0
    };
    uint64_t value = 0;
    const uint32_t read_only = REAPER_HW_CAP_MMIO_READ;

    assert(reaper_hw_uio_test_bind(fd, UINT64_C(0x70000000), 128U, 0U,
                                   read_only, &uio, &error) == REAPER_HW_OK);
    assert(reaper_hw_uio_get_region(uio, &region, &error) == REAPER_HW_OK);
    assert(reaper_hw_uio_get_bus(uio, &bus, &error) == REAPER_HW_OK);
    assert(reaper_hw_read(&bus, &region, &reg, read_only,
                          REAPER_HW_ORDER_ACQUIRE, &value, &error) == REAPER_HW_OK);
    assert(bus.read(bus.context, REAPER_HW_SPACE_MMIO, region.base,
                    32, REAPER_HW_ENDIAN_NATIVE, REAPER_HW_ORDER_RELEASE,
                    &value) == 0);
    assert(bus.read(bus.context, REAPER_HW_SPACE_MMIO, region.base,
                    32, (ReaperHwEndian)99, REAPER_HW_ORDER_RELAXED,
                    &value) == 0);
    reaper_hw_uio_close(uio);
    assert(close(fd) == 0);
}

int main(void) {
    test_physical_register_access_and_endian();
    test_capability_is_enforced_by_transport();
    test_transport_rejects_out_of_map_and_unapproved_device_paths();
    test_read_only_transport_can_read();
    puts("Linux UIO physical MMIO backend tests passed");
    return 0;
}
