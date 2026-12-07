import XCTest
@testable import ReaperNativeBridge

final class RepoBridgeTests: XCTestCase {
    func testExportedSymbolRules() {
        XCTAssertTrue(ReaperNativeBridge.isValidExportedSymbol("compile_unit::lower"))
        XCTAssertTrue(ReaperNativeBridge.isValidExportedSymbol("_entry"))
        XCTAssertFalse(ReaperNativeBridge.isValidExportedSymbol("9entry"))
        XCTAssertFalse(ReaperNativeBridge.isValidExportedSymbol("bad symbol"))
    }
}
