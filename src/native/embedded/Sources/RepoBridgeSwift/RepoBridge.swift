import RepoBridgeC

/// Validates bounded exported symbol names at the native ABI boundary.
public enum ReaperNativeBridge {
    public static func isValidExportedSymbol(_ symbol: String) -> Bool {
        symbol.withCString { reaper_native_symbol_is_valid($0, symbol.utf8.count + 1) != 0 }
    }
}
