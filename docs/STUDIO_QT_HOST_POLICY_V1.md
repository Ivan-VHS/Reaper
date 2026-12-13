# Reaper Studio Qt Host Policy v1

**Schema:** `reaper.studio.qt-host-policy.v1`  
**Executable policy:** `frameworks/studio_qt_host_policy.rpr`  
**Conformance:** `tests/studio_qt_host_policy_conformance.rpr`  
**Maturity:** Reaper build, platform and evidence contracts; no Qt host implementation is claimed by this policy.

## Language ownership

All application decisions, interaction rules, page models, permissions, validation, commands and state transitions remain in Reaper.

Qt is the native host boundary for OS windows, rendering, native input, accessibility publication, window decorations, display notifications and deployment. The primary surface is Qt Widgets. Qt Quick/QML is permitted only as a renderer for Reaper-owned descriptors; business logic, state machines and command policy in QML are forbidden.

PySide6 and PyQt6 are explicitly rejected because they move application code into Python bindings. Python may run the Reaper reference interpreter or test orchestration, but it is not an application UI implementation.

## Build and install policy

The tool catalogue includes Qt 6 and a Qt 5.15 compatibility lane; CMake is primary and qmake remains a compatibility route. Qt Creator is the supported IDE/debug front end. Qt Installer Framework, aqtinstall and Qt Maintenance Tool are SDK/package lifecycle choices. Ninja and ccache accelerate repeatable builds. vcpkg, Conan and MSYS2 are package-provider alternatives; MSVC, MinGW and Clang-family compilers are represented in the platform matrix.

The Reaper profile validates the selected lane and toolchain descriptor. It does not download SDKs, certify commercial/open-source licensing, invoke Qt Creator, or claim that a particular Qt build has been installed.

## Host module and deployment policy

Qt Widgets is the canonical desktop host. Optional renderer/host modules include Qt Quick, Qt SVG, Qt Multimedia, Qt WebEngine and Qt Remote Objects. Qt Test and Qt Quick Test are the native-host test layers. The profile catalog also records deployment tools: windeployqt, macdeployqt, linuxdeployqt, AppImage, Flatpak and Snap.

A host is responsible for choosing compatible modules and packaging only the modules the product actually uses. WebEngine is a privileged/dependency-heavy component and is not a default dependency.

## Display, DPI and native window behavior

The companion Reaper Native Windowing v1 module stores logical desktop geometry and validates display topology. The Qt host must:
- enable Windows Per-Monitor-V2 awareness before creating UI objects;
- handle WM_DPICHANGED and Qt screen-change notifications;
- query QScreen/QWindow logical and physical DPI and devicePixelRatio;
- keep saved geometry in logical pixels and let Qt/OS apply platform rounding;
- react to screenAdded/screenRemoved, window screenChanged, hot-plug, orientation and refresh-rate changes;
- restore a window whose saved monitor is missing onto the primary screen's available work area;
- test 100%, 125%, 150%, 175%, 200%, 250% and 300% plus mixed/fractional scale where supported;
- validate negative origins, portrait displays, distinct refresh rates and hot-plug.

The Reaper contract does not call Qt APIs. The host must provide truthful screen descriptors and apply Reaper's restore plan.

## Real-window and accessibility verification

The host test matrix includes Windows, macOS and Linux, plus X11, Wayland, XWayland, Xvfb and Xephyr, WSLg, Wine and VM/isolated targets. Native inspection/automation tools are catalogued for Windows (Spy++, Inspect.exe, Accessibility Insights, UI Automation and input harnesses) and Linux (xdotool, ydotool, wmctrl, xprop, xwininfo, Dogtail and screenshot tools). GammaRay and Qt Quick/QML profilers inspect the Qt host tree/renderer. ImageMagick compare and pixelmatch provide visual regression.

A green Reaper policy fixture cannot substitute for a screenshot, accessibility tree, keyboard/pointer action, real DPI switch, VM run or physical-hardware run. Native acceptance requires actual host-generated evidence for every field in the versioned evidence record.

## Test execution

Run the Reaper reference-runtime fixture with:

`python -m unittest tests.test_studio_qt_host_policy -v`

A pass means the policy catalog, toolchain descriptors, platform matrix, forbidden language bindings and evidence gate behave as specified. It does not mean Qt was built, a window was shown or any OS test environment was launched.
