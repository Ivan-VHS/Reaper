// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "ReaperNativeBridge",
    products: [.library(name: "ReaperNativeBridge", targets: ["ReaperNativeBridge"])],
    targets: [
        .target(name: "RepoBridgeC", path: "Sources/RepoBridgeC", publicHeadersPath: "include"),
        .target(name: "ReaperNativeBridge", dependencies: ["RepoBridgeC"], path: "Sources/RepoBridgeSwift"),
        .testTarget(name: "RepoBridgeTests", dependencies: ["ReaperNativeBridge"], path: "Tests/RepoBridgeTests")
    ]
)
