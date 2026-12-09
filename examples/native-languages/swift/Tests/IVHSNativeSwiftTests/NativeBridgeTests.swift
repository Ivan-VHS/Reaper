import XCTest
@testable import IVHSNativeSwift

final class NativeBridgeTests: XCTestCase {
    func testCheckedAddition() {
        XCTAssertEqual(NativeBridge.checkedAdd(19, 23), 42)
    }

    func testOverflowIsRejected() {
        XCTAssertNil(NativeBridge.checkedAdd(Int32.max, 1))
    }
}
