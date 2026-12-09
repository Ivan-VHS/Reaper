// swift-tools-version: 6.0
import PackageDescription

let package = Package(
    name: "IVHSNativeLanguageSupport",
    products: [
        .library(name: "IVHSNativeSwift", targets: ["IVHSNativeSwift"]),
        .executable(name: "ivhs-native-demo", targets: ["IVHSNativeDemo"])
    ],
    targets: [
        .target(
            name: "IVHSNative",
            path: "embedded-c",
            publicHeadersPath: "include",
            cSettings: [.unsafeFlags(["-std=c17"])]
        ),
        .target(
            name: "IVHSNativeSwift",
            dependencies: ["IVHSNative"],
            path: "swift/Sources/IVHSNativeSwift"
        ),
        .executableTarget(
            name: "IVHSNativeDemo",
            dependencies: ["IVHSNativeSwift"],
            path: "swift/Sources/IVHSNativeDemo"
        ),
        .testTarget(
            name: "IVHSNativeSwiftTests",
            dependencies: ["IVHSNativeSwift"],
            path: "swift/Tests/IVHSNativeSwiftTests"
        )
    ]
)
