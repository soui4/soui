---
name: soui-modules-build
description: 为 SOUI 4 应用决定"构建哪些模块、运行时启用哪些模块、以 DLL 还是静态 LIB 形态交付"。当用户提到 SAppCfg、SCOM_MASK、SComMgr2/SComMgr、渲染器或图片解码后端选择、log4z/translator/scriptmodule-lua/taskloop 等组件、SOUI_ENABLE_CORE_LIB / SOUI_ENABLE_COM_LIB、SOUI_BUILD_* 组件开关、find_package(soui4)、soui::all、DLL/LIB 部署，或需要照 demos/demo 的 WinMain 写应用入口时使用。与 soui-app-dev 配合：本 Skill 只管入口配置、组件装配与构建形态，控件/事件/XML 代码生成交给 soui-app-dev。
agent_created: true
---

# SOUI 模块配置与 DLL/LIB 构建

## Overview

SOUI 的"模块"有两层，必须同时对齐，否则会出现编译链接都过、运行却静默失败的情况：

1. **构建层**：CMake 决定 `soui4` 内核、`utilities4`、`swinx` 以及各组件编成 DLL 还是静态 LIB（`SOUI_ENABLE_CORE_LIB` / `SOUI_ENABLE_COM_LIB`），并决定哪些组件进构建图（`SOUI_BUILD_*`）。
2. **运行层**：应用入口决定创建哪个渲染器与图片解码器、系统/应用资源从哪里加载、是否启用日志/翻译/脚本/任务循环（`SAppCfg` + `SComMgr2`）。静态组件还要靠 `SCOM_MASK` 在编译期裁剪掉不需要的 `SCreateInstance` 引用。

`demos/demo/demo.cpp` 的 `_tWinMain` 是这两层交汇的完整范例：`.SetRender(...).SetImgDecoder(...)...` → 条件 `EnableScript` → 按 `ENABLE_BUILD_RESOURCE` / `RES_TYPE` 选资源后端 → 注册扩展控件与皮肤 → `DoConfig(&app)` → `InitXmlNamedID(...)` → 建窗口 → `app.Run(...)`。

## 生成前的固定动作

1. **先定构建形态**：默认 `SOUI_ENABLE_CORE_LIB=OFF`、`SOUI_ENABLE_COM_LIB=OFF`（内核与组件都是 DLL/SO）。要单文件静态发布或 wasm/Android/OHOS 交叉编译时才置为 `ON`。
2. **确认 ABI 配置一致**：`config/config.h.in` 把两个开关映射到 `LIB_CORE`/`DLL_CORE` 与 `LIB_SOUI_COM`/`DLL_SOUI_COM`；消费已安装的 SOUI 时还要用 `include/config/build.cfg` 对齐 `UNICODE`/`WCHAR`/`MT`/`SUPPORT_XP`（`wizard/CmakeApp/CMakeLists.txt` 就是这么做的）。
3. **先选组件集合，再定掩码**：桌面默认全量（所有 `SOUI_BUILD_*` 默认 ON，见 `__cmake/component-options.cmake`）。静态构建必须在**包含 `SAppCfg.h` / `commgr2.h` 之前**定义 `SCOM_MASK`，否则默认是 `scom_mask_scom_all`，会把构建图里没有的组件变成真实链接依赖。
4. **确认渲染器与解码器可用**：`Render_D2d` 仅 MSVC Windows；`ImgDecoder_WIC` / `ImgDecoder_Gdip` 仅 Windows。非 Windows（含 MinGW）加载的模块名带 `lib` 前缀（`libimgdecoder-stb` 等），不要硬编码 DLL 文件名。
5. **确认资源后端存在**：`SetSysRes*` / `SetAppRes*` 各自只能选一种实现（File / PeHandle / PeFile / Zip / 7z / Mem / AndroidAsset / OhosRawFile）。`ENABLE_BUILD_RESOURCE` 由 `target_compile_resources()` 定义，表示资源已编进 PE 可执行文件。
6. **确认调用顺序**：扩展控件/皮肤注册 → `cfg.DoConfig(&app)`（失败立即返回）→ `app.InitXmlNamedID(...)` → `app.SetMessageBoxTemplateResId(...)` 等依赖资源提供器的设置 → 创建窗口 → `app.Run()`。
7. **确认唯一 `INIT_R_DATA`**：入口 TU 在包含生成的 `resource.h` 前定义一次；细节按 `soui-layout-ids` Skill。
8. **确认部署方式**：DLL 形态要把组件库放到 exe 同目录 / macOS bundle 的 Frameworks；静态形态要把 `COM_DEP_LIBS` / `SWINX_DEP_LIBS` 一起链进来（`soui::all` 已封装）。

## 场景路由

| 任务 | 必读参考 | 可复制模板 |
| --- | --- | --- |
| 照 demo 写入口：渲染器、解码器、日志、翻译、脚本、资源路径 | `references/appcfg-pipeline.md` | `assets/templates/app_entry_modules.cpp` |
| 决定 `SCOM_MASK` 位、理解 `SComMgr2` 静态直链与 DLL 动态加载的差异 | `references/component-mask.md` | `assets/templates/scom_mask_config.h` |
| 用 `SOUI_ENABLE_CORE_LIB` / `SOUI_ENABLE_COM_LIB` 切 DLL 与静态库，理解导出宏与静态依赖传播 | `references/build-static-shared.md` | `assets/templates/build_config_examples.sh` |
| 用 `SOUI_BUILD_*` 开关裁剪组件，处理平台/第三方库门控与 wasm 最小构建 | `references/component-switches.md` | 同上 |
| 选系统/应用资源后端（文件、PE、zip、7z、内存、Android/OHOS） | `references/resource-backends.md` | `assets/templates/app_entry_modules.cpp` |
| 消费已安装 SOUI：`find_package(soui4)`、`soui::all`、ABI 对齐与 DLL 拷贝 | `references/consume-installed-soui.md` | `assets/templates/CMakeLists_app.txt` |
| 不用 `SAppCfg`、手动装配渲染器与组件（SoTool 风格） | `references/appcfg-pipeline.md` | `assets/templates/manual_com_mgr.cpp` |
| 静默失败、缺 DLL、链接报未解析符号、组件不生效 | `references/pitfalls.md` | — |

一次任务常跨多份（例如"改成静态链接并去掉用不到的组件"要读 build-static-shared + component-switches + component-mask + pitfalls）。按需读，不必一次全读。

## 高频硬规则

- **`SCOM_MASK` 只对静态组件生效**。`commgr2.h` 的 `#ifdef LIB_SOUI_COM` 分支用掩码做编译期 `SCreateInstance` 调用与链接裁剪；DLL 分支不看掩码，按模块名 `LoadLibrary`。静态构建里掩码多一位＝链接多一个库，少一位＝对应 `Create*` 恒返回 `FALSE`。
- **掩码必须在 `SAppCfg.h` 之前定义**，且要早于任何间接包含 `commgr2.h` 的 PCH；`commgr2.h` 里 `#ifndef SCOM_MASK` 会把它锁成 `scom_mask_scom_all`。
- **`SAppCfg::DoConfig()` 是装配总闸**：它创建渲染工厂与图片解码工厂、互相绑定、设置到 `SApplication`，再按配置加载系统/应用资源、日志、翻译和脚本。返回 `FALSE` 就不要继续建窗口。
- **`SetSysRes*` 与 `SetAppRes*` 是两套独立配置**：系统资源走 `LoadSystemNamedResource`，应用资源走 `AddResProvider(provider, uidefId)`；默认 `uidefId` 是 `uidef:xml_init`。
- **渲染器 ↔ 解码器必须配套存在**：`pRendFac->SetImgDecoderFactory(pImgDecoderFac)` 在 `DoConfig` 内部完成；手写装配时别漏。
- **静态组件要把第三方依赖暴露给最终消费者**：`COM_DEP_LIBS`（skia / lua-54 / 7z / zlib_static / curl 等）与 `SWINX_DEP_LIBS` 不会自动打进静态归档；用 `soui::all` 或在 `target_link_libraries` 里显式拼接。
- **非 Windows 的 Unix 链接器需要整组解析**：静态全链接时用 `--start-group ... --end-group` 包裹库列表，否则 `soui4` 与 `swinx` 的循环依赖会按链接顺序报未解析符号。
- **`EnableScript` 有形态门控**：demo 的写法是 `#if defined(DLL_CORE) || (defined(LIB_CORE) && defined(LIB_SOUI_COM))`；静态内核 + DLL 组件这个组合不会调用它。脚本"一行都不执行"先查这层门控与 `commgr2.h` 的静态守卫，再查 Lua 绑定。
- **`SetDllPath` 在静态构建里是空实现**：只有 DLL 分支会把目录拼到模块名前面；把 DLL 放到同目录通常最省事。
- **不要手改生成的 `config/config.h` / `build.cfg`**：它们由 `configure_file()` 从模板生成，改了下次 configure 就会被覆盖。

## 交付自检

- [ ] 构建形态已明确：内核 DLL/LIB、组件 DLL/LIB，且与消费端的 `build.cfg`（UNICODE/WCHAR/MT/XP）一致。
- [ ] 静态构建在包含 `SAppCfg.h` 之前定义了 `SCOM_MASK`，且掩码位与实际编进来的组件一一对应。
- [ ] 需要的组件在 CMake 里未被 `SOUI_BUILD_*=OFF` 关掉，也不依赖未构建的第三方目标。
- [ ] `DoConfig` 返回 `FALSE` 时有错误处理；渲染器/解码器在目标平台可用。
- [ ] 系统与应用资源各配置了一个后端；`ENABLE_BUILD_RESOURCE` 与 `RES_TYPE` 的组合经过核对。
- [ ] 控制注册、皮肤注册、`DoConfig`、`InitXmlNamedID`、`SetMessageBoxTemplateResId` 的先后顺序正确。
- [ ] `INIT_R_DATA` 只在一个编译单元定义。
- [ ] 静态链接时 `COM_DEP_LIBS` / `SWINX_DEP_LIBS` 已传播；DLL 部署时组件库在 exe 旁或 bundle 的 Frameworks 里。
- [ ] 没有把 `ROBJ_IN_CPP` 当成当前版本的实例化宏（当前用 `INIT_R_DATA`）。

## 与其他 Skill 的边界

- `soui-dev`：维护框架本身、swinx、api 门禁与框架自测；本 Skill 面向应用侧选型与装配。
- `soui-app-dev`：生成控件、事件、XML 布局、适配器等业务代码；本 Skill 只写入口/构建配置。
- `soui-layout-ids`：`resource.h` / `R.name` / `InitXmlNamedID` / FindChild 的细节；本 Skill 只规定它在启动链路中的位置。
- `soui-i18n`：语言包结构、翻译上下文与切换时序；本 Skill 只到 `EnableMultiLang` 与 `CreateTranslator` 这一层装配。
- `soui-dpi-platform`：DPI 与跨平台入口；本 Skill 只处理模块加载与库形态。
- `soui-objref`：`IObjRef` 引用计数与 `SAutoRefPtr` 所有权；本 Skill 只规定 `SCreateInstance` / `SComMgr2` 输出的是带 1 个引用的接口指针，具体接管与 DLL 边界生命周期转 soui-objref。
