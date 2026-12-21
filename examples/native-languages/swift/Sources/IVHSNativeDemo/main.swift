import IVHSNativeSwift

guard NativeBridge.checkedAdd(19, 23) == 42 else {
    fatalError("C ABI bridge returned an unexpected result")
}

print("Swift 6 -> C ABI bridge passed")
