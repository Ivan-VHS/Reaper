const std = @import("std");

/// Version of the stable Reaper-to-Zig C ABI.
pub const abi_version: u32 = 1;

/// C ABI version handshake. No allocation or runtime state is created.
export fn ivhs_reaper_zig_abi_version() callconv(.c) u32 {
    return abi_version;
}

/// Checked size arithmetic for buffers, arenas and artifact reservations.
/// Status: 0 success, 1 null output, 2 overflow.
export fn ivhs_reaper_size_add(left: usize, right: usize, out: ?*usize) callconv(.c) u8 {
    const destination = out orelse return 1;
    const sum = @addWithOverflow(left, right);
    if (sum[1] != 0) return 2;
    destination.* = sum[0];
    return 0;
}

test "ABI version is stable" {
    try std.testing.expectEqual(@as(u32, 1), ivhs_reaper_zig_abi_version());
}

test "size addition succeeds and rejects overflow" {
    var result: usize = 0;
    try std.testing.expectEqual(@as(u8, 0), ivhs_reaper_size_add(20, 22, &result));
    try std.testing.expectEqual(@as(usize, 42), result);
    try std.testing.expectEqual(@as(u8, 2), ivhs_reaper_size_add(std.math.maxInt(usize), 1, &result));
    try std.testing.expectEqual(@as(u8, 1), ivhs_reaper_size_add(1, 1, null));
}
