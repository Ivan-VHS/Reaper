import XCTest
@testable import IVHSNativeSwift

final class NativeBridgeTests: XCTestCase {
    func testCheckedAddition() {
        XCTAssertEqual(NativeBridge.checkedAdd(Int32(19), Int32(23)), 42)
        XCTAssertNil(NativeBridge.checkedAdd(Int32.max, 1))
        XCTAssertNil(NativeBridge.checkedAdd(Int32.min, -1))

        XCTAssertEqual(NativeBridge.checkedAdd(Int64.max - 1, 1), Int64.max)
        XCTAssertNil(NativeBridge.checkedAdd(Int64.max, 1))
        XCTAssertNil(NativeBridge.checkedAdd(Int64.min, -1))
    }

    func testCheckedSubtraction() {
        XCTAssertEqual(NativeBridge.checkedSubtract(42, 19), 23)
        XCTAssertEqual(NativeBridge.checkedSubtract(Int64.min, 0), Int64.min)
        XCTAssertNil(NativeBridge.checkedSubtract(Int64.min, 1))
        XCTAssertNil(NativeBridge.checkedSubtract(Int64.max, -1))
    }

    func testCheckedMultiplication() {
        XCTAssertEqual(NativeBridge.checkedMultiply(-7, 6), -42)
        XCTAssertEqual(NativeBridge.checkedMultiply(Int64.min, 1), Int64.min)
        XCTAssertEqual(NativeBridge.checkedMultiply(Int64.max, 0), 0)
        XCTAssertEqual(
            NativeBridge.checkedMultiply(-3_037_000_499, -3_037_000_499),
            9_223_372_030_926_249_001
        )
        XCTAssertNil(NativeBridge.checkedMultiply(-3_037_000_500, -3_037_000_500))
        XCTAssertNil(NativeBridge.checkedMultiply(Int64.min, -1))
        XCTAssertNil(NativeBridge.checkedMultiply(Int64.max, 2))
        XCTAssertNil(NativeBridge.checkedMultiply(Int64.min, 2))
    }
}
