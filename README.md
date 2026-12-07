<div align= "center">
<img align="center" width=200 src="./doc/logo.png" />
</div>

<div align= "center">
 <h1>SOUI 4</h1>

 <a>
    <img alt="Cross-Platform DirectUI" src="https://img.shields.io/badge/C%2B%2B-Cross--Platform%20DirectUI-brightgreen?style=for-the-badge" />
 </a>
 <a>
    <img alt="Supported platforms" src="https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20%7C%20macOS%20%7C%20iOS%20%7C%20Android%20%7C%20OHOS%20%7C%20FreeRTOS%20%7C%20WASM-blue?style=for-the-badge" />
 </a>
 <a href="https://github.com/soui4/soui/releases">
    <img alt="releases" src="https://img.shields.io/github/v/release/soui4/soui?color=blueviolet&include_prereleases&style=for-the-badge" />
 </a>
<a href="https://github.com/soui4/soui/">
    <img alt="star" src="https://img.shields.io/github/stars/soui4/soui?style=for-the-badge">
</a>

 <a href="https://2926295173.github.io/SoUIDocs">
    <img alt="usage" src="https://img.shields.io/badge/%E4%BD%BF%E7%94%A8-%E6%96%87%E6%A1%A3-yellow?style=for-the-badge"/>
</a>

 <a href="https://deepwiki.com/soui4/soui">
    <img alt="Ask DeepWiki" src="https://deepwiki.com/badge.svg"/>
</a>
</div>

## Language Versions / 语言版本

This README is available in the following languages:
- [English Version (README.md)](README.md)
- [Chinese Version (README.zh-CN.md)](README.zh-CN.md)

---

## Guide

SOUI4 is a lightweight **cross-platform** C++ DirectUI framework, continuously developed and maintained for **over a decade**; the compiled core is about 2.3 MB in its smallest Release build. The framework design draws inspiration from popular frameworks such as WTL, Android, QT, and Flash. UI presentation is based on XML configuration, with high performance (choose GDI or [Skia](https://www.oschina.net/p/skia) rendering), rich controls, and flexible extension (supports xml + lua + js), truly separating UI and logic.

SOUI4 started on Windows but is **no longer a Windows-only framework**. Thanks to the built-in **swinx** layer — a framework that re-implements the Windows API (windows.h / winuser.h / gdi.h …) on non-Windows platforms — the **same C++ UI and business code** runs on Windows, Linux, macOS, iOS, Android and HarmonyOS (OHOS). The same abstraction also carries the framework **down to bare metal** (FreeRTOS on Cortex-M) and **up into the browser** (WebAssembly). The API surface stays Win32-shaped on every target, so Windows code and habits carry over unchanged; Windows is the reference implementation, not a prerequisite. Visit the [SOUI Official Website](https://www.soui.com.cn).

## Cross-Platform Support

Windows is one of eight targets SOUI4 covers through swinx; they sit in three maturity tiers:

| Platform | Status | Windowing / Launcher | 2D Backend |
| --- | --- | --- | --- |
| **Windows** | Native | System CRT / Win32 | GDI / Direct2D |
| **Linux** | Supported | X11 (xcb) / Wayland (selected with `SWINX_LINUX_BACKEND`) + `poll()` event loop | Cairo |
| **macOS** | Supported | `NSApplication` (`SwinXApplication`) | Core Graphics |
| **iOS** | Supported | `UIApplicationMain` (hosted by `swinx_ios_entry`) | Core Graphics |
| **Android** | Supported | JVM launcher, `PlatformAPI` bridge | Cairo |
| **HarmonyOS (OHOS)** | Supported | ArkTS runtime, `PlatformAPI` bridge | Cairo |
| **FreeRTOS** | Proof of capability | No OS: a FreeRTOS task drives the pump; QEMU Cortex-M3 or ESP32-S3 real board | Cairo → framebuffer / SPI LCD |
| **WebAssembly** | Production-ready | `emscripten_set_main_loop`, JS host blits dirty rects onto a canvas | Canvas2D API |

The three tiers are not the same claim:

- **Native / Supported** (the six above) = shipping-grade builds and demos. Desktop targets
  have system-level capability verification; Android / iOS / OHOS currently rely mainly on
  cross-compilation gates, with no runtime regression in CI.
- **Production-ready** (WebAssembly, browser) = three consumers, canvas2d / cairo backends,
  optional real threads, a 35×2 assertion smoke gate, and historically verified touch,
  soft-keyboard and Chinese IME behavior on desktop and mobile browsers. The real-device
  matrix is not in CI; system-level IME, OLE drag-and-drop and application-level multi-window
  automation are still missing.
- **Proof of capability** (FreeRTOS) = the architecture was shown to absorb a new host type;
  it builds and runs `SApp` end to end on QEMU Cortex-M3 **and on an ESP32-S3 + ILI9341 SPI
  panel** with CI gating, but font metrics and `ICON:` are still stubs, glyphs are ASCII-only,
  and there is only one board. Read this as "the abstraction reaches here", not as general
  release quality. See [`soui-freertos/README.md`](./soui-freertos/README.md) and
  [`swinx/doc/swinx-wasm-design.md`](./swinx/doc/swinx-wasm-design.md).

How swinx is layered per platform:

- **Windows** does not compile swinx — it uses the system Windows SDK directly.
- **Linux / macOS / iOS** implement their platform APIs *inside* swinx and own their own message loop / launcher, so they need no extra bridge.
- **Android / HarmonyOS** are launched by the JVM / ArkTS runtime and have no launcher of their own; their platform bridges (`clipboard / window / ime / audio / path`) are filled into the C struct `PlatformAPI` and registered through `PlatformAPI_Init`.
- **FreeRTOS / WebAssembly** invert the relationship: there is no OS window manager to talk to, so the embedding application drives the pump and consumes a framebuffer. Both share the same four host seams (`framebuffer`, `input`, `pump`, `resource`), which is why the second one cost far less than the first.

The SOUI render factory (`Render_Gdi` / `Render_Skia` / `Render_D2d`) is uniform across platforms; cross-platform projects typically use **`Render_Skia`** + `ImgDecoder_Stb`. Mobile builds additionally provide `SModalView` (a modal-dialog implementation that replaces `SHostDialog`, since mobile runtimes cannot spin up their own message loop) and inertial **fling** scrolling on `SPanel`.

## Demo Screenshots

The shots below are captured from the **Widgets Gallery** demo (`WidgetsGallery.exe`) in this repository: the Overview page in the light theme and the Progress page in the dark theme. They are grabbed with the demo's own `--snapshot` mode through `PrintWindow` (no desktop input, no foreground activation); see [`demos/WidgetsGallery/README.md`](./demos/WidgetsGallery/README.md) for the full control catalog.

![Widgets Gallery - Overview (light)](./doc/demo_png/souidemo1.png)
![Widgets Gallery - Progress (dark)](./doc/demo_png/souidemo2.png)

If you are new to SOUI, download a prebuilt **Windows** demo package from CI for a quick try (no source code or dependencies needed). The same demo is built from source on the other platforms with the steps further down.

Steps:
1. Open the Actions page linked from the build badge above
2. Open a successful `build` run
3. Under `Artifacts`, download `demo-Windows-x64` (or `demo-Windows-x86` / `demo-Windows-arm64` for those architectures)
4. Extract it and run the Windows demo executables

More demos ship with this repository: build `demos/` for the main `demo` (several former standalone demos are now sections in it), plus `WidgetsGallery`, `uieditor`, `fundholdings`, `wasm-demo` and others. See [`demos/readme.md`](./demos/readme.md). The old "one repository per demo" workflow no longer applies.

## Getting Started

SOUI keeps a **Win32-shaped API** (windows / messages / GDI) on every target, so C++ background plus Win32 experience carries over directly; on Linux, macOS, iOS, Android, OHOS, FreeRTOS and WebAssembly that API surface is supplied by the bundled **swinx** layer instead of by the OS. A Windows toolchain is needed only when Windows is one of your targets.
For more details, see the [official documentation](https://www.soui.com.cn/help).

### Git Repositories
- [GitHub](https://github.com/soui4/soui)
- [Gitee](https://gitee.com/setoutsoft/soui4)
- [GitCode](https://gitcode.com/setoutsoft/soui4)

### UI Visual Designer
The latest souieditor is integrated in the demos folder. Build the demo to get souieditor.

### SOUI4JS
- JavaScript export version for client development. Repository: [soui4js](https://github.com/soui4/soui4js)
- Supports Windows, Linux, macOS.

### SOUI4PY
- Python3 version for client development. Repository: [soui4py](https://gitee.com/setoutsoft/soui4py)
- Supports Windows, Linux, macOS.

### Tutorials
- Latest [Online Tutorial](http://doc.soui.com.cn) (most complete, updated regularly)
- [Tutorial Source Code](https://gitee.com/setoutsoft/soui-docs) (host locally with http server)
- Author's [Blog](http://www.cnblogs.com/setoutsoft/)
- Author's Bilibili [Video Tutorials](https://space.bilibili.com/110611388)

## QQ Groups
- SOUI Discussion #1: [Join](http://shang.qq.com/wpa/qunwpa?idkey=9653a811a72365d798a5247d6ba6885a568bdcf51c624f906c8ce7b8fd9e4eda)
- SOUI Discussion #2: [Join](http://shang.qq.com/wpa/qunwpa?idkey=03d3294a2551beb1b54b4012086cec14b3f66d5c253debaeed241d9c623966e0)

## [![Build Instructions](https://github.com/soui4/soui/actions/workflows/build.yml/badge.svg)](https://github.com/soui4/soui/actions/workflows/build.yml)
## [![FreeRTOS gate](https://github.com/soui4/soui/actions/workflows/soui-freertos-gate.yml/badge.svg)](https://github.com/soui4/soui/actions/workflows/soui-freertos-gate.yml)
## [![WASM gate](https://github.com/soui4/soui/actions/workflows/soui-wasm-gate.yml/badge.svg)](https://github.com/soui4/soui/actions/workflows/soui-wasm-gate.yml)

### Windows
- Use CMake to generate project files, open with Visual Studio, and compile
- Or use mingw32/64: `mkdir build && cd build && cmake .. && make -j8`

### Linux
- Pull submodule swinx: `git submodule update --init`
- Install dependencies: `sudo apt install cmake git build-essential gdb libxcb1-dev libgl1-mesa-dev freeglut3-dev`
- Build: `mkdir build && cd build && cmake .. && make -j8`

### macOS
- Pull submodule swinx: `git submodule update --init`
- Install Homebrew ([China mirror](https://gitee.com/cunkai/HomebrewCN) recommended)
- Install homebrew-core and homebrew-cask: `brew tap homebrew/core && brew tap homebrew/cask`
- Install tools and dependencies: `brew install cmake ninja pkgconf glfw3 glew`
- Build: `mkdir build && cd build && cmake .. -G Ninja && ninja -j8`

### iOS
- Pull submodule swinx: `git submodule update --init`
- Generate an Xcode project and build with Xcode:
  `mkdir build && cd build && cmake .. -G Xcode -DCMAKE_SYSTEM_NAME=iOS`
- The app entry is hosted by `swinx_ios_entry()`, which wraps `UIApplicationMain`; the C++ `_tWinMain` is dispatched on the main thread after launch.
- Add -DCMAKE_OSX_SYSROOT=iphonesimulator for simulator

### Android
- Pull submodules: `git submodule update --init --recursive`
- Requirements: Android Studio with AGP 7.2.1+, a matching NDK (25.x / 26.x), CMake 3.18.1+, JDK 11/17.
- Build the minimal sample in `demos/android-demo`:
  `cd demos/android-demo && ./gradlew :app:assembleDebug` (use `gradlew.bat` on Windows), then
  `adb install -r app/build/outputs/apk/debug/app-debug.apk`.
- No prebuilt `.so` is shipped: `soui-android-lib` provides the Java platform bridge as an AAR plus
  the CMake fragment `soui4_android.cmake`, which your app `include()`s so that SOUI is compiled
  into your own `.so`. Your C++ implements `Soui4AndroidEntry` (`InitApp` / `UninitApp` /
  `ScreenStartup` / `ScreenShutdown`) and registers it with `InitSoui4AndroidEntry`.
- UI resources are read straight from the APK `assets` through `AAssetManager`. A complete business
  sample is `games/cnchess/client/android`; the step-by-step guide is
  `doc/SOUI5-Android开发入门指南.md`.

### HarmonyOS (OHOS)
- Requires the HarmonyOS SDK and DevEco Studio.
- The native layer lives under `entry/src/main/cpp`; UI resources are loaded directly from the HAP `rawfile` directory through `NativeResourceManager` (no copy to the sandbox).
- Build the OHOS module from DevEco Studio (or the `hvigor` CLI).

### FreeRTOS (bare metal)
- The `soui-freertos` submodule is the only entry point: one `include` plus one `soui_fr_project()` brings up the kernel, third-party libs, the swinx platform layer, SOUI and the packed resources. Build "mechanism" (`soui-freertos/cmake/`) is separated from each project's entry (`<project>/cmake/project.cmake`).
- QEMU Cortex-M3 (mps2-an385): `cd soui-freertos/soui_fr && ./build.sh --run` (Windows: `build.bat --run`). The wrapper locates the arm-none-eabi toolchain and QEMU, builds `soui_fr.elf` (app smoke) plus `soui_fr_selftest.elf` (swinx selftest) and boots both. Manual configure uses `-DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-arm-freertos.cmake -DCMAKE_BUILD_TYPE=MinSizeRel`.
- **ESP32-S3 real board**: `soui-freertos/esp32s3` is an ESP-IDF v5.4.1 project driving a 320x240 ILI9341 SPI panel; build/flash and serial capture are in [`soui-freertos/esp32s3/BUILD_FLASH.md`](./soui-freertos/esp32s3/BUILD_FLASH.md), frame rates and the optimization history in [`PERFORMANCE.md`](./soui-freertos/esp32s3/PERFORMANCE.md) (~40 fps with two layered animations, 56-58 fps with one).
- Host-side iteration uses `soui_sim` (FreeRTOS Windows simulator with an SDL2 window) or the copy-and-go `templates/app`; see [`soui-freertos/README.md`](./soui-freertos/README.md).

### WebAssembly
- The wasm ports and FreeRTOS share the same four host seams (framebuffer / input / pump / resources); that is why the second one cost far less than the first. The reusable browser host `tools/wasm/soui-host.js` handles canvas blit, pointer/keyboard/wheel, an IME proxy, clipboard, audio and file picking, so a new port only wires up a few C++ exports. Both targets have dedicated CI gates (badges above).
- Requires [emsdk](https://emscripten.org/docs/getting_started/downloads.html) (verified locally with 6.0.13).
- `emcmake cmake -S demos/wasm-demo -B build-wasm -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo` (each wasm port is its own standalone top-level CMake project; the SOUI library is pulled in via `add_subdirectory`).
- `cmake --build build-wasm --target soui-wasm-demo -j4`; artifacts land in `demos/wasm-demo/out/`.
- To look at it in a browser, serve with `python3 -m http.server 8080 -d demos/wasm-demo/out` and open `soui-wasm-demo.html`. Build options, verification steps and known limits are in [`demos/wasm-demo/readme.md`](./demos/wasm-demo/readme.md).
- A second, much larger WebAssembly port ships with the Chinese-chess client. Configure it as its own project: `emcmake cmake -S games/cnchess/client/wasm -B build-wasm-cnchess -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo`, then `cmake --build build-wasm-cnchess --target cnchess-wasm` (or use the wrapper script `games/cnchess/client/wasm/build-cnchess.sh`, `build-cnchess.bat` on Windows; both have a `--release` profile). Artifacts land in `games/cnchess/client/wasm/out/`; networking uses the browser-native WebSocket and threading runs on a single-threaded `TaskLoop`. See `games/cnchess/client/wasm/readme.md`.
- A third port is the fund-holdings demo. Configure it as its own project: `emcmake cmake -S demos/fundholdings/wasm -B build-wasm-fund -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DSOUI_WASM_PTHREADS=ON -DSOUI_BUILD_HTTPCLIENT=ON -DSWINX_FB_WIDTH=1440 -DSWINX_FB_HEIGHT=860`, then `cmake --build build-wasm-fund --target fundholdings-wasm` (or the wrapper `demos/fundholdings/wasm/build-fundholdings.sh`, `build-fundholdings.bat` on Windows; both have a `--release` profile). It reuses the shared browser host `tools/wasm/soui-host.js`, uses the 1440x860 desktop resources and fetches quotes through the same-origin proxy in the sibling `serve-fundholdings.py` (now self-contained, no dependency on `tools/wasm`; the build copies it and `start-server.bat` into the output directory); pthreads are on by default, so the page must be cross-origin isolated and plain `python3 -m http.server` will not work. Apache deployment files live in `demos/fundholdings/wasm/apache/` (static site + reverse proxy for `/__soui_http`). Artifacts land in `demos/fundholdings/wasm/out_pt/` (`out/` with `--no-pthreads`).
- The `fun_test` GDI suite also has a wasm leg for A/B-testing the two swinx GDI backends: `emcmake cmake -S demos/fun_test/wasm -B build-ft -G Ninja -DCMAKE_BUILD_TYPE=Debug -DSWINX_WASM_GDI_BACKEND=canvas2d` (or `cairo`), then `cmake --build build-ft --target fun_test` and `node demos/fun_test/wasm/run-node.js`. See `demos/fun_test/readme.md`.

## Contributors
See [contributors.md](./contributors.md)

## License
See [`LICENSE-en.md`](./LICENSE-en.md)
