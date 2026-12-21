import IVHSNative

public enum NativeBridge {
    public static func checkedAdd(_ lhs: Int32, _ rhs: Int32) -> Int32? {
        var result: Int32 = 0
        guard ivhs_checked_add_i32(lhs, rhs, &result) else {
            return nil
        }
        return result
    }
}
