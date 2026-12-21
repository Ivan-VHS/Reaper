import IVHSNative

/// Swift 6 facade over the reviewed, fixed-width C17 ABI.
/// Failed operations return nil and never modify a caller-visible value.
public enum NativeBridge {
    public static func checkedAdd(_ lhs: Int32, _ rhs: Int32) -> Int32? {
        var result: Int32 = 0
        guard ivhs_checked_add_i32(lhs, rhs, &result) else { return nil }
        return result
    }

    public static func checkedAdd(_ lhs: Int64, _ rhs: Int64) -> Int64? {
        var result: Int64 = 0
        guard ivhs_checked_add_i64(lhs, rhs, &result) else { return nil }
        return result
    }

    public static func checkedSubtract(_ lhs: Int64, _ rhs: Int64) -> Int64? {
        var result: Int64 = 0
        guard ivhs_checked_sub_i64(lhs, rhs, &result) else { return nil }
        return result
    }

    public static func checkedMultiply(_ lhs: Int64, _ rhs: Int64) -> Int64? {
        var result: Int64 = 0
        guard ivhs_checked_mul_i64(lhs, rhs, &result) else { return nil }
        return result
    }
}