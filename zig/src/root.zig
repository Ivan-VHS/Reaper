const std = @import("std");

const AtomicOrder = std.lang.AtomicOrder;
const STATUS_OK: u8 = 0;
const STATUS_INVALID_OUTPUT: u8 = 1;
const STATUS_OVERFLOW: u8 = 2;
const STATUS_INVALID_ARGUMENT: u8 = 3;

/// Version of the stable Reaper-to-Zig C ABI.
pub const abi_version: u32 = 1;

/// C ABI version handshake. No allocation or runtime state is created.
export fn ivhs_reaper_zig_abi_version() callconv(.c) u32 {
    return abi_version;
}

fn checkedAdd(comptime T: type, left: T, right: T) error{Overflow}!T {
    const sum = @addWithOverflow(left, right);
    if (sum[1] != 0) return error.Overflow;
    return sum[0];
}

fn checkedSubtract(comptime T: type, left: T, right: T) error{Overflow}!T {
    const difference = @subWithOverflow(left, right);
    if (difference[1] != 0) return error.Overflow;
    return difference[0];
}

fn checkedMultiply(comptime T: type, left: T, right: T) error{Overflow}!T {
    const product = @mulWithOverflow(left, right);
    if (product[1] != 0) return error.Overflow;
    return product[0];
}

fn alignForward(value: usize, alignment: usize) error{ InvalidAlignment, Overflow }!usize {
    if (alignment == 0 or (alignment & (alignment - 1)) != 0) {
        return error.InvalidAlignment;
    }
    const padded = try checkedAdd(usize, value, alignment - 1);
    return padded & ~(alignment - 1);
}

fn checkedSliceEnd(length: usize, start: usize, count: usize) error{ OutOfRange, Overflow }!usize {
    if (start > length or count > length - start) return error.OutOfRange;
    return try checkedAdd(usize, start, count);
}

fn duplicateBytes(allocator: std.mem.Allocator, source: []const u8) std.mem.Allocator.Error![]u8 {
    const copy = try allocator.alloc(u8, source.len);
    errdefer allocator.free(copy);
    @memcpy(copy, source);
    return copy;
}

/// Checked size arithmetic for the native Reaper memory kernel.
/// Status: 0 success, 1 null output, 2 overflow.
export fn ivhs_reaper_size_add(left: usize, right: usize, out: ?*usize) callconv(.c) u8 {
    const destination = out orelse return STATUS_INVALID_OUTPUT;
    const sum = checkedAdd(usize, left, right) catch return STATUS_OVERFLOW;
    destination.* = sum;
    return STATUS_OK;
}

export fn ivhs_reaper_size_multiply(left: usize, right: usize, out: ?*usize) callconv(.c) u8 {
    const destination = out orelse return STATUS_INVALID_OUTPUT;
    const product = checkedMultiply(usize, left, right) catch return STATUS_OVERFLOW;
    destination.* = product;
    return STATUS_OK;
}

export fn ivhs_reaper_size_align_forward(value: usize, alignment: usize, out: ?*usize) callconv(.c) u8 {
    const destination = out orelse return STATUS_INVALID_OUTPUT;
    const aligned = alignForward(value, alignment) catch |failure| {
        return switch (failure) {
            error.InvalidAlignment => STATUS_INVALID_ARGUMENT,
            error.Overflow => STATUS_OVERFLOW,
        };
    };
    destination.* = aligned;
    return STATUS_OK;
}

export fn ivhs_reaper_slice_end(length: usize, start: usize, count: usize, out: ?*usize) callconv(.c) u8 {
    const destination = out orelse return STATUS_INVALID_OUTPUT;
    const end = checkedSliceEnd(length, start, count) catch |failure| {
        return switch (failure) {
            error.OutOfRange => STATUS_INVALID_ARGUMENT,
            error.Overflow => STATUS_OVERFLOW,
        };
    };
    destination.* = end;
    return STATUS_OK;
}

export fn ivhs_reaper_i64_add_checked(left: i64, right: i64, out: ?*i64) callconv(.c) u8 {
    const destination = out orelse return STATUS_INVALID_OUTPUT;
    const sum = checkedAdd(i64, left, right) catch return STATUS_OVERFLOW;
    destination.* = sum;
    return STATUS_OK;
}

export fn ivhs_reaper_i64_subtract_checked(left: i64, right: i64, out: ?*i64) callconv(.c) u8 {
    const destination = out orelse return STATUS_INVALID_OUTPUT;
    const difference = checkedSubtract(i64, left, right) catch return STATUS_OVERFLOW;
    destination.* = difference;
    return STATUS_OK;
}

export fn ivhs_reaper_i64_multiply_checked(left: i64, right: i64, out: ?*i64) callconv(.c) u8 {
    const destination = out orelse return STATUS_INVALID_OUTPUT;
    const product = checkedMultiply(i64, left, right) catch return STATUS_OVERFLOW;
    destination.* = product;
    return STATUS_OK;
}

export fn ivhs_reaper_i64_add_wrapping(left: i64, right: i64, out: ?*i64) callconv(.c) u8 {
    const destination = out orelse return STATUS_INVALID_OUTPUT;
    destination.* = left +% right;
    return STATUS_OK;
}

export fn ivhs_reaper_i64_add_saturating(left: i64, right: i64, out: ?*i64) callconv(.c) u8 {
    const destination = out orelse return STATUS_INVALID_OUTPUT;
    destination.* = left +| right;
    return STATUS_OK;
}

/// Portable vector operation. The compiler selects the target's legal lowering.
export fn ivhs_reaper_f32x4_add(
    left: ?*const [4]f32,
    right: ?*const [4]f32,
    out: ?*[4]f32,
) callconv(.c) u8 {
    const lhs = left orelse return STATUS_INVALID_OUTPUT;
    const rhs = right orelse return STATUS_INVALID_OUTPUT;
    const destination = out orelse return STATUS_INVALID_OUTPUT;

    const a: @Vector(4, f32) = .{ lhs.*[0], lhs.*[1], lhs.*[2], lhs.*[3] };
    const b: @Vector(4, f32) = .{ rhs.*[0], rhs.*[1], rhs.*[2], rhs.*[3] };
    const sum = a + b;
    destination.* = .{ sum[0], sum[1], sum[2], sum[3] };
    return STATUS_OK;
}

fn atomicFetchAdd(comptime ordering: AtomicOrder, value: *i64, operand: i64) i64 {
    return @atomicRmw(i64, value, .Add, operand, ordering);
}

/// Memory-order ABI values: 0 monotonic, 1 acquire, 2 release, 3 acq_rel, 4 seq_cst.
export fn ivhs_reaper_atomic_fetch_add_i64(
    value: ?*i64,
    operand: i64,
    memory_order: u8,
    previous: ?*i64,
) callconv(.c) u8 {
    const target = value orelse return STATUS_INVALID_OUTPUT;
    const previous_out = previous orelse return STATUS_INVALID_OUTPUT;
    const old_value = switch (memory_order) {
        0 => atomicFetchAdd(.monotonic, target, operand),
        1 => atomicFetchAdd(.acquire, target, operand),
        2 => atomicFetchAdd(.release, target, operand),
        3 => atomicFetchAdd(.acq_rel, target, operand),
        4 => atomicFetchAdd(.seq_cst, target, operand),
        else => return STATUS_INVALID_ARGUMENT,
    };
    previous_out.* = old_value;
    return STATUS_OK;
}

pub const IvhsReaperTypeLayout = extern struct {
    size: usize,
    alignment: usize,
    bit_width: usize,
};

fn describeType(comptime T: type) IvhsReaperTypeLayout {
    const bit_width = switch (@typeInfo(T)) {
        .int => |info| info.bits,
        .float => |info| info.bits,
        else => @sizeOf(T) * 8,
    };
    return .{
        .size = @sizeOf(T),
        .alignment = @alignOf(T),
        .bit_width = bit_width,
    };
}

/// Type IDs are fixed by ivhs_reaper_zig.h; unknown IDs are rejected.
export fn ivhs_reaper_type_layout(type_id: u32, out: ?*IvhsReaperTypeLayout) callconv(.c) u8 {
    const destination = out orelse return STATUS_INVALID_OUTPUT;
    const layout = switch (type_id) {
        1 => describeType(u8),
        2 => describeType(i16),
        3 => describeType(u32),
        4 => describeType(i64),
        5 => describeType(usize),
        6 => describeType(f32),
        7 => describeType(f64),
        8 => describeType(*anyopaque),
        else => return STATUS_INVALID_ARGUMENT,
    };
    destination.* = layout;
    return STATUS_OK;
}

export fn ivhs_reaper_pointer_width_bits() callconv(.c) u32 {
    return @intCast(@sizeOf(usize) * 8);
}

fn setOnScopeExit(value: *u8) void {
    defer value.* = 42;
}

fn setOnError(value: *u8) error{Expected}!void {
    errdefer value.* = 7;
    return error.Expected;
}

test "ABI version is stable" {
    try std.testing.expectEqual(@as(u32, 1), ivhs_reaper_zig_abi_version());
}

test "checked size addition and multiplication preserve output on overflow" {
    var result: usize = 0;
    try std.testing.expectEqual(@as(u8, 0), ivhs_reaper_size_add(20, 22, &result));
    try std.testing.expectEqual(@as(usize, 42), result);
    try std.testing.expectEqual(@as(u8, 2), ivhs_reaper_size_add(std.math.maxInt(usize), 1, &result));
    try std.testing.expectEqual(@as(usize, 42), result);
    try std.testing.expectEqual(@as(u8, 1), ivhs_reaper_size_add(1, 1, null));

    try std.testing.expectEqual(@as(u8, 0), ivhs_reaper_size_multiply(6, 7, &result));
    try std.testing.expectEqual(@as(usize, 42), result);
    try std.testing.expectEqual(@as(u8, 2), ivhs_reaper_size_multiply(std.math.maxInt(usize), 2, &result));
    try std.testing.expectEqual(@as(usize, 42), result);
}

test "alignment and slice bounds are checked before output mutation" {
    var result: usize = 999;
    try std.testing.expectEqual(@as(u8, 0), ivhs_reaper_size_align_forward(13, 8, &result));
    try std.testing.expectEqual(@as(usize, 16), result);
    try std.testing.expectEqual(@as(u8, 3), ivhs_reaper_size_align_forward(13, 3, &result));
    try std.testing.expectEqual(@as(usize, 16), result);
    try std.testing.expectEqual(@as(u8, 2), ivhs_reaper_size_align_forward(std.math.maxInt(usize), 8, &result));
    try std.testing.expectEqual(@as(u8, 0), ivhs_reaper_slice_end(10, 4, 6, &result));
    try std.testing.expectEqual(@as(usize, 10), result);
    try std.testing.expectEqual(@as(u8, 3), ivhs_reaper_slice_end(10, 9, 2, &result));
    try std.testing.expectEqual(@as(usize, 10), result);
}

test "fixed-width checked, wrapping and saturating integer operations" {
    var result: i64 = 123;
    try std.testing.expectEqual(@as(u8, 0), ivhs_reaper_i64_add_checked(20, 22, &result));
    try std.testing.expectEqual(@as(i64, 42), result);
    try std.testing.expectEqual(@as(u8, 2), ivhs_reaper_i64_add_checked(std.math.maxInt(i64), 1, &result));
    try std.testing.expectEqual(@as(i64, 42), result);
    try std.testing.expectEqual(@as(u8, 2), ivhs_reaper_i64_subtract_checked(std.math.minInt(i64), 1, &result));
    try std.testing.expectEqual(@as(u8, 2), ivhs_reaper_i64_multiply_checked(std.math.maxInt(i64), 2, &result));
    try std.testing.expectEqual(@as(u8, 0), ivhs_reaper_i64_add_wrapping(std.math.maxInt(i64), 1, &result));
    try std.testing.expectEqual(std.math.minInt(i64), result);
    try std.testing.expectEqual(@as(u8, 0), ivhs_reaper_i64_add_saturating(std.math.maxInt(i64), 1, &result));
    try std.testing.expectEqual(std.math.maxInt(i64), result);
}

test "vector and atomic operations keep their ABI boundaries explicit" {
    const left = [4]f32{ 1, 2, 3, 4 };
    const right = [4]f32{ 10, 20, 30, 40 };
    var sum: [4]f32 = undefined;
    try std.testing.expectEqual(@as(u8, 0), ivhs_reaper_f32x4_add(&left, &right, &sum));
    try std.testing.expectEqualSlices(f32, &.{ 11, 22, 33, 44 }, &sum);
    try std.testing.expectEqual(@as(u8, 1), ivhs_reaper_f32x4_add(null, &right, &sum));

    var counter: i64 = 10;
    var previous: i64 = 0;
    try std.testing.expectEqual(@as(u8, 0), ivhs_reaper_atomic_fetch_add_i64(&counter, 5, 3, &previous));
    try std.testing.expectEqual(@as(i64, 10), previous);
    try std.testing.expectEqual(@as(i64, 15), counter);
    try std.testing.expectEqual(@as(u8, 3), ivhs_reaper_atomic_fetch_add_i64(&counter, 1, 99, &previous));
    try std.testing.expectEqual(@as(i64, 15), counter);
}

test "compile-time type layout uses target size and alignment" {
    var layout: IvhsReaperTypeLayout = undefined;
    try std.testing.expectEqual(@as(u8, 0), ivhs_reaper_type_layout(4, &layout));
    try std.testing.expectEqual(@sizeOf(i64), layout.size);
    try std.testing.expectEqual(@alignOf(i64), layout.alignment);
    try std.testing.expectEqual(@bitSizeOf(i64), layout.bit_width);
    try std.testing.expectEqual(@as(u8, 3), ivhs_reaper_type_layout(99, &layout));
    try std.testing.expectEqual(@as(u32, @sizeOf(usize) * 8), ivhs_reaper_pointer_width_bits());
}

test "explicit allocation and reverse-order cleanup use caller-owned allocator" {
    const source = "Reaper";
    const copy = try duplicateBytes(std.testing.allocator, source);
    defer std.testing.allocator.free(copy);
    try std.testing.expectEqualSlices(u8, source, copy);
}

test "fixed-buffer and arena allocators report bounded allocation behavior" {
    var storage = [_]u8{0} ** 16;
    var fixed = std.heap.FixedBufferAllocator.init(&storage);
    const fixed_allocator = fixed.allocator();

    const full = try fixed_allocator.alloc(u8, storage.len);
    defer fixed_allocator.free(full);
    try std.testing.expectError(error.OutOfMemory, fixed_allocator.alloc(u8, 1));

    var arena = std.heap.ArenaAllocator.init(std.testing.allocator);
    defer arena.deinit();
    const first = try duplicateBytes(arena.allocator(), "owned by arena");
    const second = try duplicateBytes(arena.allocator(), "same lifetime");
    try std.testing.expectEqualStrings("owned by arena", first);
    try std.testing.expectEqualStrings("same lifetime", second);
}

test "defer and errdefer run on their specified exit paths" {
    var value: u8 = 0;
    setOnScopeExit(&value);
    try std.testing.expectEqual(@as(u8, 42), value);

    value = 0;
    try std.testing.expectError(error.Expected, setOnError(&value));
    try std.testing.expectEqual(@as(u8, 7), value);
}
