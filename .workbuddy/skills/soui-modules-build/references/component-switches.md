# SOUI_BUILD_* 组件开关与平台门控

## 事实来源

- `__cmake/component-options.cmake`（所有开关统一定义，默认 ON）
- `components/CMakeLists.txt`（各组件子目录的加入条件与第三方目标门控）
- `CMakeLists.txt:265-269`（include 时机必须在 `third-part` 之前）
- `__cmake/wasm-lib-config.cmake:19-32`（wasm 最小构建）
- `demos/fundholdings/wasm/CMakeLists.txt` 与 `demos/wasm-demo/wasm/CMakeLists.txt`（app 顶层挑选组件）

## 开关清单

`__cmake/component-options.cmake` 用 `option(SOUI_BUILD_<NAME> ... ON)` 把默认值写进 CMake cache：

```
IMGDECODER_STB   IMGDECODER_WIC   IMGDECODER_GDIP
RENDER_GDI       RENDER_SKIA      RENDER_D2D
LOG4Z            TASKLOOP         HTTPCLIENT
RES_IPC          RES_ZIP          RES_7ZIP
SCRIPT_LUA       TRANSLATOR       NETWORK          WS
```

命令行关掉某个组件：

```bash
cmake -S . -B build -DSOUI_BUILD_SCRIPT_LUA=OFF -DSOUI_BUILD_WS=OFF -DSOUI_BUILD_RES_7ZIP=OFF
```

## 为什么必须在 third-part 之前 include

根 `CMakeLists.txt:265-269` 的注释解释得很清楚：最初只在 `components/CMakeLists.txt` 里用普通 `set()` 定义开关，作用域仅限 components 子树；而 `third-part` 先被 `add_subdirectory`，读到的就是"未定义"，于是 lua-54 不进构建图、应用层也拿不到同一个值，最终表现为 `scriptmodule-lua` 编了但没链接、功能静默丢失。现在统一在 `__cmake/component-options.cmake` 用 `option()` 写进 cache，整个构建图读到同一个值。

**生成应用工程时不要自己另造一套组件变量名**，一律用 `SOUI_BUILD_*`。

## components/CMakeLists.txt 的门控规则

桌面 / Android / OHOS 分支（`components/CMakeLists.txt:67-131`）：

- 基础组件：`IMGDECODER_STB`、`RENDER_GDI`、`TASKLOOP`、`LOG4Z`、`HTTPCLIENT`、`RENDER_SKIA`、`SCRIPT_LUA`、`TRANSLATOR`、`NETWORK` 各由同名开关控制。
- Windows 专属：`IMGDECODER_WIC`、`IMGDECODER_GDIP`、`RENDER_D2D` 还要求 `CMAKE_SYSTEM_NAME MATCHES Windows`。
- `RES_ZIP` → `resprovider-zip`；`RES_7ZIP` → `resprovider-7zip` 且要求 `TARGET 7z`（Android 不编 7z，自动跳过）。
- `RES_IPC` → `SIpcObject`；`WS` 还要求 `TARGET websockets`（`SOUI_BUILD_WS=OFF` 或平台不支持时自然跳过）。
- `SCRIPT_LUA` 与 `TRANSLATOR` 已无编译期耦合：关掉 translator 时 Lua 模块里的 `CreateTranslatorMgr` 会被 `SOUI_BUILD_TRANSLATOR` 包住，不会引用其符号。

WASM 分支（`SOUI_WASM_MINIMAL=ON`）：

- 只从 `IMGDECODER_STB`、`RENDER_GDI`、`TASKLOOP`、`HTTPCLIENT`、`SCRIPT_LUA`、`TRANSLATOR`、`WS`、`RES_ZIP` 中挑选；第三方库不进图。
- `SOUI_BUILD_HTTPCLIENT` 在 wasm 下由各 app 显式打开（走同步 XHR 后端，不需要 libcurl/openssl）；`wasm-lib-config.cmake` 默认把它置 OFF。
- app 顶层 CMake 在 `add_subdirectory(<soui4>)` 之前 include `wasm-lib-config.cmake`，并用 `-Dxxx=OFF`/`ON` 决定最小集；入口 `SCOM_MASK` 必须与此一致。

## 与 SCOM_MASK 的对应关系

CMake 开关决定"库存不存在"，`SCOM_MASK` 决定"静态链接时引用不引用"。两者必须同步：

| 能力 | CMake 开关 | SCOM_MASK 位 |
| --- | --- | --- |
| Skia 渲染 | `SOUI_BUILD_RENDER_SKIA` | `scom_mask_render_skia` |
| GDI 渲染 | `SOUI_BUILD_RENDER_GDI` | `scom_mask_render_gdi` |
| Stb 解码 | `SOUI_BUILD_IMGDECODER_STB` | `scom_mask_imgdecoder_stb` |
| zip 资源 | `SOUI_BUILD_RES_ZIP` | `scom_mask_resprovider_zip` |
| 7z 资源 | `SOUI_BUILD_RES_7ZIP` | `scom_mask_resprovider_7z` |
| Lua 脚本 | `SOUI_BUILD_SCRIPT_LUA` | `scom_mask_script_lua` |
| 翻译 | `SOUI_BUILD_TRANSLATOR` | `scom_mask_translator` |
| 日志 | `SOUI_BUILD_LOG4Z` | `scom_mask_log4z` |
| 任务循环 | `SOUI_BUILD_TASKLOOP` | `scom_mask_taskloop` |
| HTTP | `SOUI_BUILD_HTTPCLIENT` | `scom_mask_httpclient` |
| IPC / network / ws | `SOUI_BUILD_RES_IPC` / `NETWORK` / `WS` | `scom_mask_ipcobject` / `network` / `ws` |

DLL 形态下 `SCOM_MASK` 不生效，但关掉 `SOUI_BUILD_*` 后相应的 DLL 不会生成；应用若仍调用 `Create*`，会在运行时加载失败。

## 裁剪前的检查清单

1. 要用的后端是否真的被 `SAppCfg` 引用：`SetRender(Render_Skia)` 需要 `RENDER_SKIA`，`SetImgDecoder(ImgDecoder_Stb)` 需要 `IMGDECODER_STB`。
2. 资源后端：`SetAppResZip/7z` 需要 `RES_ZIP` / `RES_7ZIP`；只从文件或 PE 加载则不需要。
3. 附加能力：`EnableMultiLang` 需要 `TRANSLATOR`，`SetLog` 需要 `LOG4Z`，`EnableScript` 需要 `SCRIPT_LUA`，异步任务需要 `TASKLOOP`。
4. 扩展控件：`ExtendCtrls`（`controls.extend`）不是 `SOUI_BUILD_*` 组件，demo 无条件 `target_link_libraries(demo ... ExtendCtrls)`。
5. 第三方门控：`WS` 依赖 `websockets` 目标、`RES_7ZIP` 依赖 `7z` 目标；关掉第三方库时对应组件自动跳过，不要反过来假定开关无效。
6. 静态构建重编译后要确认 `config/config.h` 与 `build.cfg` 已随新的 cache 值刷新，避免旧宏残留。
