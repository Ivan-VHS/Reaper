const std = @import("std");

pub const q16_one: i32 = 65_536;

const max_i32: i64 = 2_147_483_647;
const min_i32: i64 = -2_147_483_648;

fn saturateI32(value: i64) i32 {
    if (value > max_i32) return 2_147_483_647;
    if (value < min_i32) return -2_147_483_648;
    return @intCast(value);
}

pub fn q16Add(left: i32, right: i32) i32 {
    return saturateI32(@as(i64, left) + @as(i64, right));
}

pub fn q16Sub(left: i32, right: i32) i32 {
    return saturateI32(@as(i64, left) - @as(i64, right));
}

pub fn q16Mul(left: i32, right: i32) i32 {
    const product = @as(i64, left) * @as(i64, right);
    return saturateI32(@divTrunc(product, @as(i64, q16_one)));
}

pub fn q16Div(numerator: i32, denominator: i32) ?i32 {
    if (denominator == 0) return null;
    const scaled = @as(i64, numerator) * @as(i64, q16_one);
    return saturateI32(@divTrunc(scaled, @as(i64, denominator)));
}

pub const Aabb = struct {
    center_x: i32,
    center_y: i32,
    half_width: i32,
    half_height: i32,
};

pub const Contact = struct {
    penetration_q16: i64,
    normal_x: i32,
    normal_y: i32,
};

fn absI64(value: i64) i64 {
    return if (value < 0) -value else value;
}

/// AABB edges are half-open. Equal penetration chooses X for stable tie-breaking.
pub fn aabbContact(left: Aabb, right: Aabb) ?Contact {
    if (left.half_width <= 0 or left.half_height <= 0 or
        right.half_width <= 0 or right.half_height <= 0)
    {
        return null;
    }

    const dx = @as(i64, right.center_x) - @as(i64, left.center_x);
    const dy = @as(i64, right.center_y) - @as(i64, left.center_y);
    const overlap_x = @as(i64, left.half_width) + @as(i64, right.half_width) - absI64(dx);
    const overlap_y = @as(i64, left.half_height) + @as(i64, right.half_height) - absI64(dy);

    if (overlap_x <= 0 or overlap_y <= 0) return null;

    if (overlap_x <= overlap_y) {
        return .{
            .penetration_q16 = overlap_x,
            .normal_x = if (dx >= 0) 1 else -1,
            .normal_y = 0,
        };
    }

    return .{
        .penetration_q16 = overlap_y,
        .normal_x = 0,
        .normal_y = if (dy >= 0) 1 else -1,
    };
}

test "Q16.16 addition and subtraction saturate" {
    try std.testing.expectEqual(@as(i32, 2_147_483_647), q16Add(2_147_483_647, 1));
    try std.testing.expectEqual(@as(i32, -2_147_483_648), q16Sub(-2_147_483_648, 1));
    try std.testing.expectEqual(@as(i32, 65_536), q16Sub(131_072, 65_536));
}

test "Q16.16 multiplication truncates toward zero" {
    try std.testing.expectEqual(@as(i32, 49_152), q16Mul(98_304, 32_768));
    try std.testing.expectEqual(@as(i32, -49_152), q16Mul(98_304, -32_768));
}

test "Q16.16 division rejects zero denominator" {
    try std.testing.expectEqual(@as(?i32, 21_845), q16Div(65_536, 196_608));
    try std.testing.expectEqual(@as(?i32, null), q16Div(65_536, 0));
}

test "AABB contact chooses X on a tie" {
    const left = Aabb{ .center_x = 0, .center_y = 0, .half_width = 65_536, .half_height = 65_536 };
    const right = Aabb{ .center_x = 0, .center_y = 0, .half_width = 65_536, .half_height = 65_536 };
    const contact = aabbContact(left, right).?;
    try std.testing.expectEqual(@as(i64, 131_072), contact.penetration_q16);
    try std.testing.expectEqual(@as(i32, 1), contact.normal_x);
    try std.testing.expectEqual(@as(i32, 0), contact.normal_y);
}

test "AABB edge touching is not contact" {
    const left = Aabb{ .center_x = 0, .center_y = 0, .half_width = 65_536, .half_height = 65_536 };
    const right = Aabb{ .center_x = 131_072, .center_y = 0, .half_width = 65_536, .half_height = 65_536 };
    try std.testing.expect(aabbContact(left, right) == null);
}

test "AABB rejects non-positive extents" {
    const left = Aabb{ .center_x = 0, .center_y = 0, .half_width = 0, .half_height = 65_536 };
    const right = Aabb{ .center_x = 0, .center_y = 0, .half_width = 65_536, .half_height = 65_536 };
    try std.testing.expect(aabbContact(left, right) == null);
}
