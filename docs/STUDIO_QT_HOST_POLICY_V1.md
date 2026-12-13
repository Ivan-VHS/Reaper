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

Qt Widgets is the canonical desktop host. Optional renderer/host modules include Qt Quick, Qt Quick Controls, Qt SVG, Qt Multimedia, Qt WebEngine and Qt Remote Objects. Qt Quick/QML must render state supplied by Reaper and may not make product decisions. Qt Design Studio is a layout/prototyping tool for that renderer contract; Qt Linguist manages translation catalogs but localization keys and fallbacks stay owned by Reaper.

Qt Test and Qt Quick Test are the native-host test layers. The profile catalog also records deployment tools: windeployqt, macdeployqt, linuxdeployqt, AppImage, Flatpak and Snap.

A host is responsible for choosing compatible modules and packaging only the modules the product actually uses. WebEngine is a privileged/dependency-heavy component and is not a default dependency.

## Display, DPI and native window behavior

The companion Reaper Native Windowing v1 module stores logical desktop geometry and validates display topology. The Qt host must:

- Enable Windows Per-Monitor-V2 awareness before creating UI objects with SetProcessDpiAwarenessContext.
- Handle WM_DPICHANGED; use GetDpiForWindow, GetDpiForMonitor, AdjustWindowRectExForDpi and EnableNonClientDpiScaling where the selected Windows/Qt integration requires them.
- Query QScreen geometry, availableGeometry, logicalDotsPerInch, physicalDotsPerInch, devicePixelRatio, refreshRate, orientation, name and hardware metadata; query QWindow devicePixelRatio and screen association, and react to screenChanged.
- Use QWindow::setScreen only for explicit window placement/handoff; listen for QGuiApplication screenAdded/screenRemoved and QScreen topology changes.
- Keep saved geometry in logical pixels and let Qt/OS apply platform rounding policy through QGuiApplication::setHighDpiScaleFactorRoundingPolicy.
- Recompute raster density on screen changes; prefer SVG and QIcon theme names, with @2x/@3x resources as fallbacks. Respect QPixmap devicePixelRatio.
- Test 100%, 125%, 150%, 175%, 200%, 250% and 300%, plus mixed/fractional scale where supported.
- Validate negative origins, portrait displays, distinct refresh rates, unplug/replug, primary-screen changes and work-area changes.

Qt High DPI settings/environment used by the host test harness include QT_AUTO_SCREEN_SCALE_FACTOR, QT_SCALE_FACTOR, QT_SCREEN_SCALE_FACTORS, QT_ENABLE_HIGHDPI_SCALING and QT_SCALE_FACTOR_ROUNDING_POLICY. These are controlled test variables, not application preferences.

For Linux, record Wayland fractional scaling and X11 scaling separately. Test GDK_SCALE, GDK_DPI_SCALE, Xft.dpi, xrdb, xrandr and desktop text-scaling settings. Never treat a successful XWayland run as proof of native Wayland correctness.

The Reaper contract does not call Qt APIs. The host must provide truthful screen descriptors and apply Reaper's restore plan.

## Multi-monitor diagnostics and recovery

The monitor matrix includes horizontal, vertical, portrait and mixed-DPI layouts, negative coordinates, different refresh rates, cloned/extended modes, second-screen-only mode and hot-plug. On Linux, diagnostics can use xrandr/arandr, kscreen-doctor, wlr-randr, swaymsg and gnome-randr. On Windows, test the native Display Settings path and Win+P transitions.

Optional third-party diagnostic utilities include DisplayFusion Free, Dual Monitor Tools, PowerToys FancyZones, Monitorian and ClickMonitorDDC. Custom Resolution Utility, EDID readers, Virtual Display Driver and Parsec Virtual Display Driver are lab aids only. They are not production dependencies and must not silently change the user's display configuration.

## Real-window, accessibility and visual verification

The host test matrix includes Windows, macOS and Linux, plus X11, Wayland, XWayland, Xvfb and Xephyr; WSL2 with WSLg; Wine; Windows Sandbox; Hyper-V; VirtualBox; VMware Workstation Player; QEMU; and real hardware.

Windows inspection includes Spy++, Inspect.exe, Accessibility Insights, UI Automation, Window Spy, WinSpy++, Process Explorer, Process Monitor and the Sysinternals Suite. UI automation options include pywinauto, WinAppDriver, AutoHotkey and AutoIt. They orchestrate tests only; they are not application logic.

Linux inspection includes xdotool, ydotool, wmctrl, xprop, xwininfo and Dogtail; LDTP may be used where maintained in the target distribution. External cross-platform harness options include SikuliX, PyAutoGUI, Appium Desktop and Robot Framework. Playwright/Selenium are reserved for explicitly web-based surfaces, not evidence of a native Qt window.

GammaRay/Qt Inspector, Qt Creator Debugger, gdb, lldb, WinDbg and Visual Studio Debugger inspect native-host behavior. Qt Quick Profiler and QML Profiler are renderer diagnostics only; they do not authorize QML-owned business logic.

Capture options include Snipping Tool, ShareX, OBS Studio, Flameshot, scrot, Spectacle and ScreenToGif. Visual regression uses stable window-size/theme/font fixtures with ImageMagick compare or pixelmatch. Compare only after masking dynamic timestamps, cursor blink and other explicitly declared volatile regions; never mask layout, clipping, focus or contrast regressions.

A green Reaper policy fixture cannot substitute for a screenshot, accessibility tree, keyboard/pointer action, real DPI switch, VM run or physical-hardware run. Native acceptance requires actual host-generated evidence for every field in the versioned evidence record.

## Test execution

Run the Reaper reference-runtime fixture with:

`python -m unittest tests.test_studio_qt_host_policy -v`

A pass means the policy catalog, toolchain descriptors, platform matrix, forbidden language bindings and evidence gate behave as specified. It does not mean Qt was built, a window was shown or any OS test environment was launched.


## Additional DPI and display acceptance

For a Qt 5.15 compatibility build, apply the Qt-version-appropriate high-DPI application attributes before QApplication construction, including AA_EnableHighDpiScaling and AA_UseHighDpiPixmaps where required by that Qt version. Qt 6 builds use the supported Qt 6 high-DPI path; do not apply legacy attributes blindly.

QGuiApplication::screens and primaryScreen provide the display list and primary output. QScreen::virtualSiblings helps reason about virtual desktop groups. QWindow::setScreen and screenChanged govern explicit moves and observed screen transitions. Persist geometry in Reaper's versioned logical-pixel descriptor; saveGeometry/restoreGeometry may be used by the host only as a platform serialization detail, not as a second source of truth.

Exercise horizontal, vertical, portrait and mixed-DPI arrangements, negative desktop coordinates, different refresh rates, duplicated/cloned displays, extended desktop and second-screen-only mode. Test Win+P and Windows Display Settings transitions. Connect and disconnect HDMI and DisplayPort displays when the rig supports them. Verify that all windows remain reachable and that a returned monitor restores the correct logical geometry.