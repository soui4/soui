# SCOM_MASK 与 SComMgr2：组件的编译期裁剪和运行期加载

## 事实来源

- `components/commask.h`（位定义）
- `components/commgr2.h`（静态分支 / DLL 分支两套实现）
- `utilities/include/com-loader.hpp`（DLL 名与导出函数）
- `demos/fundholdings/wasm/fundholdings_main.cpp:24-30`、`demos/wasm-demo/soui_main.cpp:43-50`（掩码必须先定义）
- `games/cnchess/server/server.cpp`、`games/upgrade/server/server.cpp`（服务端最小掩码）
- `components/ScriptModule-LUA/doc/lua模块升级记录与踩坑备忘.md:77-81`（静态守卫历史 bug）

## 掩码位与组件名

`SCOM_MASK` 默认 `scom_mask_scom_all`（`0xffffffff`），在 `commgr2.h:9-11` 里由 `#ifndef` 兜底。位定义（`commask.h`）：

| 位常量 | bit | 组件目标 / 模块名（MSVC Windows） | 非 Windows / MinGW 模块名 |
| --- | --- | --- | --- |
| `scom_mask_translator` | 0 | `translator` | `libtranslator` |
| `scom_mask_log4z` | 1 | `log4z` | `liblog4z` |
| `scom_mask_taskloop` | 2 | `taskloop` | `libtaskloop` |
| `scom_mask_render_skia` | 3 | `render-skia` | `librender-skia` |
| `scom_mask_render_gdi` | 4 | `render-gdi` | `librender-gdi` |
| `scom_mask_render_d2d` | 5 | `render-d2d` | `librender-d2d` |
| `scom_mask_imgdecoder_gdip` | 6 | `imgdecoder-gdip` | `libimgdecoder-gdip` |
| `scom_mask_imgdecoder_stb` | 7 | `imgdecoder-stb` | `libimgdecoder-stb` |
| `scom_mask_imgdecoder_wic` | 8 | `imgdecoder-wic` | `libimgdecoder-wic` |
| `scom_mask_resprovider_zip` | 9 | `resprovider-zip` | `libresprovider-zip` |
| `scom_mask_resprovider_7z` | 10 | `resprovider-7zip` | `libresprovider-7zip` |
| `scom_mask_script_lua` | 11 | `scriptmodule-lua` | `libscriptmodule-lua` |
| `scom_mask_ipcobject` | 12 | `sipcobject` | `libsipcobject` |
| `scom_mask_httpclient` | 13 | `httpclient` | `libhttpclient` |
| `scom_mask_network` | 14 | `network` | `libnetwork` |
| `scom_mask_ws` | 15 | `ws` | `libws` |

注意 `scom_mask_ipcobject` 对应的库名是 `sipcobject`，`scom_mask_script_lua` 对应 `scriptmodule-lua`——两者名字不完全一致。

## 两套 SComMgr2 实现

### 静态组件（`LIB_SOUI_COM`，`commgr2.h:45-267`）

- 直接声明各组件的 `namespace XXX { BOOL SCreateInstance(IObjRef**); }`，由 `SComMgr2::Create*` 直接调用。
- 每个方法用 `#if (SCOM_MASK & scom_mask_xxx)` 包住；位关闭时走 `return FALSE`，**不产生对该组件 `SCreateInstance` 的引用**。这就是静态构建里掩码能瘦链接的原因。
- `SetDllPath()` 是空实现。
- `CreateImgDecoder(name)` 会把名字转小写，接受 `imgdecoder-stb` 与 `libimgdecoder-stb` 两种写法；不在掩码内的名字走 `SASSERT(0)` 并返回 `FALSE`。
- 平台守卫：`render_d2d` 还要求 `_WIN32 && !__MINGW32__`，`imgdecoder_gdip/wic` 要求 `_WIN32`。

### 动态组件（`DLL_SOUI_COM`，`commgr2.h:270-395`）

- `SComMgr2` 持有多个 `SComLoader`，每个 `Create*` 用对应模块名调用 `CreateInstance`。
- `SComLoader::CreateInstance`（`com-loader.hpp:27-59`）会依次尝试平台扩展名：`.dll` / `.dylib` / `.so`；Windows 下若加载 `xxx` 失败且名字不以 `lib` 开头，还会再试 `libxxx.dll`。
- 从模块中取导出的 `SCreateInstance` 符号（签名 `BOOL (*)(IObjRef**)`）。
- `SetDllPath(path)` 生效，会自动补尾部分隔符（`\` 或 `/`）；不设置时依赖系统 DLL 搜索路径。
- **掩码在这套分支里完全不参与**；想要"不加载某组件"就不要调用对应的 `Create*`，或者干脆构建时去掉那个组件。

## 定义掩码的位置（最容易踩的坑）

`SAppCfg.h:5` 直接 `#include <commgr2.h>`，所以：

```cpp
// 正确：在任何可能间接包含 commgr2.h 的头之前
#include <commask.h>
#define SCOM_MASK (scom_mask_render_gdi | scom_mask_imgdecoder_stb | scom_mask_taskloop)
#include "stdafx.h"       // 若 PCH 里有 SAppCfg.h，也必须在它之后才 include
#include <SAppCfg.h>
```

wasm 入口的注释写得很直接：掩码多一位就会把构建图里没有的组件变成真实链接依赖；`resprovider-zip` / `resprovider-7zip` 的重复定义甚至会在链接期报 duplicate symbol。

## 常用组合

| 场景 | 建议掩码 | 说明 |
| --- | --- | --- |
| 桌面默认（DLL 组件） | 不定义 | 默认全掩码；DLL 分支不看掩码，按需要调用 `Create*` 即可 |
| 桌面静态组件、只用 GDI + Stb | `scom_mask_render_gdi \| scom_mask_imgdecoder_stb` | 若再开 `EnableMultiLang`，必须补 `scom_mask_translator` |
| 服务端（无 UI） | `scom_mask_log4z \| scom_mask_taskloop`（`games/cnchess/server`） | 不链接渲染与解码组件 |
| wasm 最小构建 | `scom_mask_render_gdi \| scom_mask_imgdecoder_stb \| scom_mask_taskloop`（`demos/wasm-demo`） | 浏览器无 `dlopen`，必须静态；掩码与 `-DSOUI_BUILD_*` 同步 |
| 需要 zip/7z 资源 | 补 `scom_mask_resprovider_zip` / `scom_mask_resprovider_7z` | 静态构建下 `SResLoader::LoadResFromZip/7z` 会引用它们 |

## 组件 API 形态

组件以 `SOUI_COM_C BOOL SOUI_COM_API SCreateInstance(IObjRef **)` 暴露工厂（`components/render-skia/render-skia.h:596`）；`sdef.h:38-48` 在 `LIB_SOUI_COM` 下把 `SOUI_COM_API` defined 为空、`SOUI_COM_C` 为空，在 DLL 形态下给 Windows 加 `__declspec(dllexport)` 与 `EXTERN_C`。因此静态链接时看到的是 C++ 命名空间里的 `SCreateInstance`，DLL 加载时取的是 C 链接符号。

历史坑：`SComMgr2::CreateScrpit_Lua` 曾错误地加过 `defined(DLL_SOUI_COM)` 守卫，导致静态 COM 构建下 Lua 工厂恒为 `FALSE` 且无日志；该守卫已删除。遇到"静态构建脚本不执行"，先确认用的是当前 `commgr2.h`，再确认入口 TU 重编译过。
