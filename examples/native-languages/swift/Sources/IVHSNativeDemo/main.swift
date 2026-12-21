import IVHSNativeSwift

guard NativeBridge.checkedAdd(Int32(19), Int32(23)) == 42,
      NativeBridge.checkedMultiply(Int64(6), Int64(7)) == 42,
      NativeBridge.checkedMultiply(Int64.max, 2) == nil else {
    fatalError("C17 overflow-safe arithmetic bridge failed")
}

print("Swift 6 -> C17 checked arithmetic bridge passed")